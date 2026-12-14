"""GitHub Repository Similarity Crawler, Ranker, and Auto-Starrer.

This module implements a three-stage pipeline to discover open-source repositories
architecturally and semantically similar to a target repository (default:
`kv244/NeonSynth`), export a detailed similarity report to CSV, and optionally
star the top matches via GitHub's GraphQL API.

Architecture Overview:
    1. **Stage 1 — Candidate Discovery & Hydration (Crawl):**
       - Seeds the candidate pool via domain-specific GitHub Search queries
         targeting C++ audio/DSP topics and CMake JUCE signatures.
       - Embeds repository documentation (`README.md`, description, topics) in
         batches using a local Ollama embedding endpoint (`/api/embed`), caching
         vectors and raw JSON payloads in SQLite keyed by `(nameWithOwner, pushedAt)`.
       - Performs a two-hop "proxy stargazer graph" expansion: takes the top 5
         semantic peers and inspects other C++ repositories their recent stargazers
         have starred, hydrating newly discovered repos in batched GraphQL alias
         queries.

    2. **Stage 2 — Hybrid Similarity Scoring (Identify):**
       - Computes a weighted composite score combining:
         * **Semantic Similarity ($S_{\text{semantic}}$):** Cosine similarity
           (via dot product of L2-normalized vectors) between repository embeddings.
         * **Tech-Stack Overlap ($S_{\text{stack}}$):** Jaccard similarity over
           GitHub topics and DSP/build signatures extracted from `CMakeLists.txt`
           and `README.md`.
         * **Collaborative Graph Signal ($S_{\text{graph}}$):** Normalized co-star
           frequency across top peers (automatically redistributes weight to semantic
           and stack signals if public stargazer lists return no edges).

    3. **Stage 3 — Paced Starring & CSV Export (Act):**
       - Stars top unstarred candidates above `--min-score` using the GraphQL
         `addStar` mutation (or previews them in dry-run mode) with fixed inter-request
         delays to avoid GitHub's secondary rate limits.
       - Exports the full ranked dataset to CSV after starring so `already_starred`
         reflects any newly added stars.

Install (no GPU needed):
    pip install httpx numpy
    ollama pull nomic-embed-text
    export GITHUB_TOKEN=...        # Classic PAT, public_repo scope
Run a dry run first and read the CSV before choosing --min-score; only use
--star for picks you checked by hand (bulk starring can look like inauthentic
activity to GitHub).

Requirements:
    - Python 3.10+
    - Third-party packages: `httpx`, `numpy`
    - Local Ollama server running with `nomic-embed-text` pulled
    - Environment variable `GITHUB_TOKEN` set to a Classic PAT with `public_repo` scope

Usage:
    # Preview ranked matches and dry-run starring
    python crawler.py --max-stars 10

    # Execute live starring on GitHub
    python crawler.py --star --max-stars 10
"""

import argparse
import asyncio
import csv
import json
import os
import re
import sqlite3
import sys
from datetime import datetime, timezone
import httpx
import numpy as np

# ==============================================================================
# Configuration & Scoring Hyperparameters
# ==============================================================================
TARGET_REPO = "kv244/NeonSynth"
GITHUB_TOKEN = os.environ.get("GITHUB_TOKEN", "")  # checked in main(), not on import
OLLAMA_URL = "http://localhost:11434/api/embed"
EMBED_MODEL = "nomic-embed-text"
EMBED_BATCH_SIZE = 32
# Bump CACHE_VERSION whenever the embedded text or stored payload changes: it is part
# of the SQLite table name, so old vectors/payloads are ignored rather than mixed in.
CACHE_VERSION = 2
TABLE = f"repos_v{CACHE_VERSION}"
DB_PATH = "neonsynth_crawler.db"
CSV_OUTPUT_PATH = "neonsynth_similar_repos.csv"

# Domain-specific GitHub search qualifiers tailored to C++ / JUCE synthesizers.
# Using multiple targeted queries avoids the 1,000-result cap per search query
# and surfaces niche DSP projects that omit broad tags.
SEED_QUERIES = [
    "topic:juce language:cpp stars:>5",
    "topic:synthesizer language:cpp stars:>10",
    "topic:granular-synthesis language:cpp",
    "topic:audio-dsp language:cpp stars:>10",
    '"juce_add_plugin" synthesizer language:cpp',
]

# Hybrid similarity weights (must sum to 1.0).
# When stargazer expansion yields edges, collaborative filtering supplements
# content-based similarity; otherwise weights redistribute to (0.70, 0.30, 0.0).
W_SEMANTIC = 0.55
W_STACK = 0.25
W_GRAPH = 0.20

# nomic-embed-text was trained with task prefixes; documents need this one.
EMBED_PREFIX = "search_document: "

# Typical totals land around 0.45-0.55 (cosine 0.5-0.8, Jaccard 0.1-0.3), so 0.65 would
# match almost nothing. Check the dry-run CSV, then tune.
DEFAULT_MIN_SCORE = 0.50

# ==============================================================================
# GraphQL Fragments, Queries, and Mutations
# ==============================================================================

# Reusable GraphQL field selection fetching metadata, star status, topics, and
# raw text blobs for README.md and CMakeLists.txt in a single round-trip.
REPO_FIELDS = """
  id
  nameWithOwner
  url
  description
  stargazerCount
  viewerHasStarred
  pushedAt
  isArchived
  isFork
  primaryLanguage { name }
  repositoryTopics(first: 15) { nodes { topic { name } } }
  readme: object(expression: "HEAD:README.md") { ... on Blob { text } }
  readme_lc: object(expression: "HEAD:readme.md") { ... on Blob { text } }
  readme_mixed: object(expression: "HEAD:Readme.md") { ... on Blob { text } }
  readme_rst: object(expression: "HEAD:README.rst") { ... on Blob { text } }
  readme_txt: object(expression: "HEAD:README") { ... on Blob { text } }
  cmake: object(expression: "HEAD:CMakeLists.txt") { ... on Blob { text } }
"""

QUERY_SINGLE_REPO = f"""
query($owner: String!, $name: String!) {{
  repository(owner: $owner, name: $name) {{
    {REPO_FIELDS}
  }}
}}
"""

QUERY_SEARCH = f"""
query($q: String!, $cursor: String) {{
  search(query: $q, type: REPOSITORY, first: 50, after: $cursor) {{
    pageInfo {{ hasNextPage endCursor }}
    nodes {{
      ... on Repository {{
        {REPO_FIELDS}
      }}
    }}
  }}
}}
"""

# Two-hop collaborative filtering query: inspects the 25 most recent stargazers
# of a high-similarity peer and retrieves their 20 most recently starred repos.
QUERY_STARGAZER_EXPANSION = """
query($owner: String!, $name: String!) {
  repository(owner: $owner, name: $name) {
    stargazers(first: 25, orderBy: {field: STARRED_AT, direction: DESC}) {
      nodes {
        login
        starredRepositories(first: 20, orderBy: {field: STARRED_AT, direction: DESC}) {
          nodes {
            nameWithOwner
            pushedAt
            primaryLanguage { name }
            isArchived
            isFork
          }
        }
      }
    }
  }
}
"""

MUTATION_ADD_STAR = """
mutation($starrableId: ID!) {
  addStar(input: {starrableId: $starrableId}) {
    starrable {
      viewerHasStarred
    }
  }
}
"""


README_KEYS = ("readme", "readme_lc", "readme_mixed", "readme_rst", "readme_txt")


def readme_text(repo: dict) -> str:
    """Returns the first non-empty README variant (README.md, readme.md, .rst, ...)."""
    for key in README_KEYS:
        text = (repo.get(key) or {}).get("text")
        if text:
            return text
    return ""


# ==============================================================================
# SQLite Persistence Layer
# ==============================================================================
def init_db() -> sqlite3.Connection:
    """Initializes the SQLite cache database for repository payloads and vectors.

    The cache is keyed by `name_with_owner` and invalidated automatically when
    `pushed_at` changes on GitHub, preventing redundant Ollama embedding calls
    across incremental runs.

    Returns:
        An active `sqlite3.Connection` with the `repos` table ensured.
    """
    conn = sqlite3.connect(DB_PATH)
    conn.execute(f"""
        CREATE TABLE IF NOT EXISTS {TABLE} (
            name_with_owner TEXT PRIMARY KEY,
            pushed_at TEXT,
            raw_json TEXT,
            embedding BLOB
        )
    """)
    conn.commit()
    return conn


def get_cached_repo(
    conn: sqlite3.Connection,
    name: str,
    pushed_at: str,
) -> tuple[dict | None, np.ndarray | None]:
    """Retrieves a cached repository payload and embedding if still fresh.

    Args:
        conn: Active SQLite connection.
        name: Full repository identifier in `'owner/name'` format.
        pushed_at: ISO-8601 timestamp of the repository's latest push on GitHub.

    Returns:
        A `(raw_dict, embedding_array)` tuple if cached and matching `pushed_at`;
        otherwise `(None, None)`.
    """
    row = conn.execute(
        f"SELECT pushed_at, raw_json, embedding FROM {TABLE} WHERE name_with_owner = ?",
        (name,),
    ).fetchone()
    if row and row[0] == pushed_at and row[2] is not None:
        raw = json.loads(row[1]) if row[1] else None
        emb = np.frombuffer(row[2], dtype=np.float32)
        return raw, emb
    return None, None


def save_repos_batch(conn: sqlite3.Connection, items: list[tuple[dict, np.ndarray]]) -> None:
    """Upserts a batch of repository payloads and float32 embeddings into SQLite.

    Args:
        conn: Active SQLite connection.
        items: Sequence of `(repo_dict, normalized_embedding)` pairs.
    """
    conn.executemany(
        f"""
        INSERT INTO {TABLE} (name_with_owner, pushed_at, raw_json, embedding)
        VALUES (?, ?, ?, ?)
        ON CONFLICT(name_with_owner) DO UPDATE SET
            pushed_at = excluded.pushed_at,
            raw_json = excluded.raw_json,
            embedding = excluded.embedding
        """,
        [
            (
                repo["nameWithOwner"],
                repo["pushedAt"],
                json.dumps(repo),
                emb.astype(np.float32).tobytes(),
            )
            for repo, emb in items
        ],
    )
    conn.commit()


# ==============================================================================
# GitHub GraphQL & Ollama Embedding Clients
# ==============================================================================
async def gh_graphql(
    client: httpx.AsyncClient,
    query: str,
    variables: dict | None = None,
    allow_partial: bool = False,
) -> dict:
    """Executes a GitHub GraphQL request with automatic rate-limit backoff.

    Waits and retries (up to 4 attempts) on HTTP 403/429 rate limits and on the
    HTTP 200 `RATE_LIMITED` GraphQL error, honoring `Retry-After` /
    `X-RateLimit-Reset`. Auth failures (401, or a 403 that is not a rate limit)
    raise at once.

    Args:
        client: Configured `httpx.AsyncClient` with Bearer authorization.
        query: GraphQL query or mutation string.
        variables: Optional dictionary of GraphQL query variables.
        allow_partial: If True, returns `payload["data"]` even when non-fatal
            field-level errors exist (useful for batch alias queries where a
            single repository may have been deleted or made private).

    Returns:
        The `"data"` dictionary from the GraphQL JSON response.

    Raises:
        RuntimeError: If GraphQL returns fatal errors or rate-limit retries are
            exhausted.
    """
    payload_body: dict = {"query": query}
    if variables:
        payload_body["variables"] = variables

    for attempt in range(4):
        resp = await client.post("https://api.github.com/graphql", json=payload_body)

        if resp.status_code == 401 or (resp.status_code == 403 and not _is_rate_limited(resp)):
            # Bad token or missing scope: waiting will not help.
            raise RuntimeError(
                f"GitHub refused the request (HTTP {resp.status_code}): check GITHUB_TOKEN. "
                f"{resp.text[:200]}"
            )
        if resp.status_code in (403, 429):
            await _wait_for_rate_limit(resp, attempt)
            continue

        resp.raise_for_status()
        payload = resp.json()

        if "errors" in payload:
            # The primary GraphQL rate limit arrives as HTTP 200 + RATE_LIMITED.
            if any(e.get("type") == "RATE_LIMITED" for e in payload["errors"]):
                await _wait_for_rate_limit(resp, attempt)
                continue
            if allow_partial and payload.get("data"):
                return payload["data"]
            raise RuntimeError(f"GraphQL error: {payload['errors']}")
        return payload["data"]

    raise RuntimeError("GitHub rate limit retries exhausted")


def _is_rate_limited(resp: httpx.Response) -> bool:
    """True for a 403/429 that is a rate limit (not an auth failure)."""
    return (
        resp.status_code == 429
        or "retry-after" in resp.headers
        or resp.headers.get("x-ratelimit-remaining") == "0"
        or "rate limit" in resp.text.lower()
    )


async def _wait_for_rate_limit(resp: httpx.Response, attempt: int) -> None:
    """Sleeps until Retry-After / X-RateLimit-Reset (capped at 15 min), else linear backoff."""
    wait = 15 * (attempt + 1)
    if "retry-after" in resp.headers:
        wait = int(resp.headers["retry-after"])
    elif resp.headers.get("x-ratelimit-remaining") == "0" and "x-ratelimit-reset" in resp.headers:
        wait = int(resp.headers["x-ratelimit-reset"]) - int(datetime.now(timezone.utc).timestamp()) + 1
    wait = max(1, min(wait, 900))
    print(f"[RATE LIMIT] Waiting {wait}s...", flush=True)
    await asyncio.sleep(wait)


async def fetch_repos_batch(
    client: httpx.AsyncClient,
    repo_names: list[str],
    batch_size: int = 25,
) -> list[dict]:
    """Hydrates full metadata for multiple repositories using dynamic GraphQL aliases.

    Packing 25 `repository(owner, name)` lookups into a single aliased GraphQL
    query reduces network overhead and GraphQL point consumption by ~25x compared
    to individual requests.

    Args:
        client: Authenticated GitHub `httpx.AsyncClient`.
        repo_names: List of `'owner/name'` strings to fetch.
        batch_size: Maximum repositories per GraphQL request (default: 25).

    Returns:
        List of populated repository dictionaries.
    """
    hydrated: list[dict] = []
    total = len(repo_names)

    for i in range(0, total, batch_size):
        chunk = repo_names[i : i + batch_size]
        aliases = []
        for idx, full_name in enumerate(chunk):
            owner, name = full_name.split("/", 1)
            aliases.append(
                f"r{idx}: repository(owner: {json.dumps(owner)}, name: {json.dumps(name)}) "
                f"{{ {REPO_FIELDS} }}"
            )

        batch_query = "query {\n" + "\n".join(aliases) + "\n}"
        data = await gh_graphql(client, batch_query, allow_partial=True)
        if data:
            for repo in data.values():
                if repo:
                    hydrated.append(repo)

        print(f"  Hydrated {min(i + batch_size, total)}/{total} graph-discovered repos...", flush=True)
        await asyncio.sleep(0.4)

    return hydrated


async def refresh_star_states(client: httpx.AsyncClient, repos: list[dict]) -> None:
    """Overwrites `viewerHasStarred` on cached payloads, which go stale between runs."""
    for i in range(0, len(repos), 50):
        chunk = repos[i : i + 50]
        aliases = []
        for idx, repo in enumerate(chunk):
            owner, name = repo["nameWithOwner"].split("/", 1)
            aliases.append(
                f"r{idx}: repository(owner: {json.dumps(owner)}, name: {json.dumps(name)}) "
                "{ nameWithOwner viewerHasStarred }"
            )
        data = await gh_graphql(client, "query {\n" + "\n".join(aliases) + "\n}", allow_partial=True)
        state = {v["nameWithOwner"]: v["viewerHasStarred"] for v in (data or {}).values() if v}
        for repo in chunk:
            if repo["nameWithOwner"] in state:
                repo["viewerHasStarred"] = state[repo["nameWithOwner"]]
        await asyncio.sleep(0.4)


async def get_embeddings_batch(client: httpx.AsyncClient, texts: list[str]) -> list[np.ndarray]:
    """Generates L2-normalized dense embeddings via Ollama's batch `/api/embed` endpoint.

    Pre-normalizing vectors to unit length ($||v||_2 = 1$) allows cosine similarity
    to be computed later via a fast dot product ($u . v$).

    Args:
        client: `httpx.AsyncClient` pointing at the local Ollama instance.
        texts: Batch of text documents to embed.

    Returns:
        List of 1D `np.float32` unit-norm embedding arrays.
    """
    resp = await client.post(
        OLLAMA_URL,
        json={"model": EMBED_MODEL, "input": texts, "truncate": True},
    )
    resp.raise_for_status()
    raw_vectors = resp.json()["embeddings"]

    normalized: list[np.ndarray] = []
    for raw in raw_vectors:
        vec = np.array(raw, dtype=np.float32)
        norm = np.linalg.norm(vec)
        normalized.append(vec / norm if norm > 0 else vec)
    return normalized


async def embed_repositories(
    conn: sqlite3.Connection,
    ollama_client: httpx.AsyncClient,
    repos: list[dict],
    embeddings_map: dict[str, np.ndarray],
    label: str = "candidates",
) -> None:
    """Populates `embeddings_map` using SQLite cache hits first, then batched Ollama calls.

    Args:
        conn: Active SQLite cache connection.
        ollama_client: `httpx.AsyncClient` for Ollama API requests.
        repos: List of repository metadata dicts to embed.
        embeddings_map: Mutable dictionary updated in-place with `{nameWithOwner: vec}`.
        label: Human-readable stage label for progress output.
    """
    uncached: list[dict] = []
    cached_hits = 0

    for repo in repos:
        rname = repo["nameWithOwner"]
        if rname in embeddings_map:
            continue
        _, cached_emb = get_cached_repo(conn, rname, repo["pushedAt"])
        if cached_emb is not None:
            embeddings_map[rname] = cached_emb
            cached_hits += 1
        else:
            uncached.append(repo)

    total_uncached = len(uncached)
    print(
        f"Embedding {label}: {cached_hits} loaded from cache, {total_uncached} to compute via Ollama...",
        flush=True,
    )

    for i in range(0, total_uncached, EMBED_BATCH_SIZE):
        batch = uncached[i : i + EMBED_BATCH_SIZE]
        docs = [build_document(r) for r in batch]
        vecs = await get_embeddings_batch(ollama_client, docs)

        to_save: list[tuple[dict, np.ndarray]] = []
        for repo, vec in zip(batch, vecs):
            embeddings_map[repo["nameWithOwner"]] = vec
            to_save.append((repo, vec))

        save_repos_batch(conn, to_save)
        print(
            f"  Embedded {min(i + EMBED_BATCH_SIZE, total_uncached)}/{total_uncached} {label}...",
            flush=True,
        )


# ==============================================================================
# Feature Extraction & Candidate Filtering
# ==============================================================================
def build_document(repo: dict) -> str:
    """Constructs a structured text representation of a repository for embedding.

    Combines repository name, description, topic tags, and the first 3,500
    characters of `README.md` (truncating boilerplate badges/changelogs at the
    bottom while keeping architectural summaries near the top).

    Args:
        repo: Repository dictionary returned by GraphQL.

    Returns:
        Formatted text string ready for embedding.
    """
    topics = ", ".join(t["topic"]["name"] for t in repo["repositoryTopics"]["nodes"])
    desc = repo.get("description") or ""
    readme = readme_text(repo)[:3500]
    return f"{EMBED_PREFIX}Repository: {repo['nameWithOwner']}\nDescription: {desc}\nTopics: {topics}\nREADME:\n{readme}"


# Whole-word matches: "au" must not hit "audio", "fm" must not hit "format". Identifier
# characters (letters, digits, underscore) count as word characters, so "clap" is not
# found inside "clapper", while "juce_dsp" is still found inside "juce::juce_dsp".
_SIGNATURES = (
    "juce_add_plugin", "juce::juce_dsp", "juce_dsp", "vst3", "au",
    "simd", "blep", "polyblep", "svf", "granular", "wavetable",
    "fm", "phase modulation", "bessel", "volterra", "sequencer",
    "clap", "lv2", "iplug2", "chowdsp", "faust",
)
SIGNATURE_RES = {
    sig: re.compile(r"(?<![a-z0-9_])" + re.escape(sig) + r"(?![a-z0-9_])")
    for sig in _SIGNATURES
}


def extract_stack_tokens(repo: dict) -> set[str]:
    """Extracts normalized technology, DSP, and build-system tokens for Jaccard matching.

    Scans repository topics alongside `CMakeLists.txt` and `README.md` for
    domain-specific audio framework and synthesis primitives (e.g., `juce_dsp`,
    `blep`, `svf`, `granular`, `volterra`, `clap`).

    Args:
        repo: Repository dictionary containing topics, `cmake`, and `readme` blobs.

    Returns:
        Set of lowercase feature tokens.
    """
    tokens = {f"topic:{t['topic']['name'].lower()}" for t in repo["repositoryTopics"]["nodes"]}

    cmake = ((repo.get("cmake") or {}).get("text") or "").lower()
    readme = readme_text(repo).lower()
    combined = f"{cmake}\n{readme}"

    for sig in _SIGNATURES:
        if SIGNATURE_RES[sig].search(combined):
            tokens.add(sig)
    return tokens


def is_active_candidate(repo: dict, max_age_days: int = 730) -> bool:
    """Filters out forks, archived projects, self-matches, and stale repositories.

    Args:
        repo: Repository dictionary from GraphQL.
        max_age_days: Maximum allowed days since last push (default: 730 / 2 years).

    Returns:
        True if the repository is an active, original candidate; False otherwise.
    """
    if not repo or repo.get("isArchived") or repo.get("isFork"):
        return False
    if repo["nameWithOwner"].lower() == TARGET_REPO.lower():
        return False
    pushed_str = repo.get("pushedAt")
    if not pushed_str:
        return False
    pushed = datetime.fromisoformat(pushed_str.replace("Z", "+00:00"))
    return (datetime.now(timezone.utc) - pushed).days <= max_age_days


# ==============================================================================
# CSV Reporting & Auto-Starring Actions
# ==============================================================================
def export_to_csv(filepath: str, scored_results: list[tuple], target_stack: set[str]) -> None:
    """Writes ranked repository results and breakdown metrics to a UTF-8 CSV file.

    Args:
        filepath: Destination CSV file path.
        scored_results: Sorted list of `(total, sem, stack, graph, source, repo)` tuples.
        target_stack: Feature token set of `TARGET_REPO` used to compute shared tokens.
    """
    fieldnames = [
        "rank",
        "total_score",
        "semantic_score",
        "stack_score",
        "graph_score",
        "already_starred",
        "source",
        "name_with_owner",
        "stars",
        "pushed_at",
        "matched_stack_tokens",
        "topics",
        "url",
        "description",
    ]
    with open(filepath, mode="w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        for idx, (score, sem_s, stk_s, grp_s, source, repo) in enumerate(scored_results, 1):
            cand_stack = extract_stack_tokens(repo)
            shared_tokens = sorted(target_stack & cand_stack)
            topics = ", ".join(t["topic"]["name"] for t in repo["repositoryTopics"]["nodes"])
            writer.writerow({
                "rank": idx,
                "total_score": f"{score:.4f}",
                "semantic_score": f"{sem_s:.4f}",
                "stack_score": f"{stk_s:.4f}",
                "graph_score": f"{grp_s:.4f}",
                "already_starred": repo.get("viewerHasStarred", False),
                "source": source,
                "name_with_owner": repo["nameWithOwner"],
                "stars": repo["stargazerCount"],
                "pushed_at": repo["pushedAt"][:10],
                "matched_stack_tokens": ", ".join(shared_tokens),
                "topics": topics,
                "url": repo["url"],
                "description": (repo.get("description") or "").replace("\n", " ").strip(),
            })


async def star_top_matches(
    client: httpx.AsyncClient,
    scored_results: list[tuple],
    min_score: float,
    max_stars: int,
    delay: float,
    execute_star: bool,
) -> int:
    """Stars top unstarred repositories meeting `min_score` (or previews in dry-run).

    Iterates through `scored_results` in descending score order, skips repos
    where `viewerHasStarred` is already True, and mutates `repo["viewerHasStarred"]`
    in-place upon success so downstream CSV exports reflect the updated state.

    Args:
        client: Authenticated GitHub `httpx.AsyncClient`.
        scored_results: Sorted list of scored candidate tuples.
        min_score: Minimum hybrid similarity threshold required to star.
        max_stars: Cap on the number of new stars applied in a single execution.
        delay: Pause in seconds between consecutive `addStar` mutations.
        execute_star: If True, executes live `addStar` mutations; if False, logs
            a dry-run preview without modifying GitHub state.

    Returns:
        Number of repositories starred (or matched in dry-run mode).
    """
    mode = "LIVE" if execute_star else "DRY-RUN"
    print(f"\n--- Stage 3: Auto-Star (min_score={min_score}, max_stars={max_stars}, mode={mode}) ---", flush=True)

    starred_count = 0
    for score, _, _, _, _, repo in scored_results:
        if starred_count >= max_stars or score < min_score:
            break

        rname = repo["nameWithOwner"]
        if repo.get("viewerHasStarred"):
            print(f"[SKIP] Already starred: {rname} (score: {score:.3f})")
            continue

        if not execute_star:
            print(f"[DRY-RUN] Would star: {rname} (score: {score:.3f})")
            starred_count += 1
        else:
            if "id" not in repo:
                print(f"[WARN] Missing node ID for {rname}, skipping.")
                continue
            try:
                await gh_graphql(client, MUTATION_ADD_STAR, {"starrableId": repo["id"]})
                repo["viewerHasStarred"] = True
                print(f"[STARRED] {rname} (score: {score:.3f})", flush=True)
                starred_count += 1
                await asyncio.sleep(delay)
            except Exception as e:
                print(f"[ERROR] Failed to star {rname}: {e}")
                break

    if starred_count == 0:
        print("No new repositories met the threshold for starring.")
    return starred_count


# ==============================================================================
# Main Pipeline Orchestrator
# ==============================================================================
async def main(args: argparse.Namespace) -> None:
    """Orchestrates crawling, embedding, hybrid ranking, starring, and CSV export."""
    if not GITHUB_TOKEN:
        sys.exit("GITHUB_TOKEN is not set. Export a Classic PAT with public_repo scope first.")
    conn = init_db()
    try:
        await _run(args, conn)
    finally:
        conn.close()


async def _run(args: argparse.Namespace, conn: sqlite3.Connection) -> None:
    """Runs the three stages against an open cache connection."""
    gh_headers = {"Authorization": f"Bearer {GITHUB_TOKEN}"}

    async with httpx.AsyncClient(headers=gh_headers, timeout=30.0) as gh_client, \
               httpx.AsyncClient(timeout=120.0) as ollama_client:

        # ----------------------------------------------------------------------
        # STAGE 1: CRAWL & EMBED CANDIDATES
        # ----------------------------------------------------------------------
        print(f"--- Stage 1: Crawling peers for {TARGET_REPO} ---", flush=True)
        owner, name = TARGET_REPO.split("/")
        target_data = await gh_graphql(gh_client, QUERY_SINGLE_REPO, {"owner": owner, "name": name})
        target_repo = target_data["repository"]

        embeddings: dict[str, np.ndarray] = {}
        await embed_repositories(conn, ollama_client, [target_repo], embeddings, label="target repo")
        target_emb = embeddings[target_repo["nameWithOwner"]]
        target_stack = extract_stack_tokens(target_repo)

        candidates: dict[str, dict] = {}
        discovery_source: dict[str, str] = {}

        # Execute paginated topic/code search across domain seed queries
        for q in SEED_QUERIES:
            cursor = None
            for _ in range(3):  # Cap at 3 pages (150 repos) per seed query
                data = await gh_graphql(gh_client, QUERY_SEARCH, {"q": q, "cursor": cursor})
                search_block = data["search"]
                for node in search_block["nodes"]:
                    if is_active_candidate(node):
                        rname = node["nameWithOwner"]
                        candidates[rname] = node
                        discovery_source[rname] = "topic_search"
                if not search_block["pageInfo"]["hasNextPage"]:
                    break
                cursor = search_block["pageInfo"]["endCursor"]
                await asyncio.sleep(0.4)

        print(f"Collected {len(candidates)} candidate repos from topic/code search.", flush=True)

        # Generate or load cached embeddings for all initial candidates
        await embed_repositories(conn, ollama_client, list(candidates.values()), embeddings, label="initial candidates")

        # Two-hop proxy stargazer graph expansion:
        # Select top 5 semantic matches as proxies to overcome cold-start sparsity
        preliminary = sorted(
            candidates.values(),
            key=lambda r: float(embeddings[r["nameWithOwner"]] @ target_emb),
            reverse=True,
        )[:5]

        print("Expanding stargazer graph across top 5 semantic peers...", flush=True)
        co_star_counts: dict[str, int] = {}
        newly_discovered_meta: dict[str, str] = {}

        for idx, peer in enumerate(preliminary, 1):
            p_owner, p_name = peer["nameWithOwner"].split("/")
            print(f"  [{idx}/5] Checking stargazers of {peer['nameWithOwner']}...", flush=True)
            g_data = await gh_graphql(
                gh_client,
                QUERY_STARGAZER_EXPANSION,
                {"owner": p_owner, "name": p_name},
                allow_partial=True,
            )
            stargazers = ((g_data or {}).get("repository") or {}).get("stargazers", {}).get("nodes", [])
            for user in stargazers:
                if not user:
                    continue
                for starred in user["starredRepositories"]["nodes"]:
                    if not is_active_candidate(starred):
                        continue
                    lang = (starred.get("primaryLanguage") or {}).get("name")
                    if lang == "C++":
                        sname = starred["nameWithOwner"]
                        co_star_counts[sname] = co_star_counts.get(sname, 0) + 1
                        if sname not in candidates:
                            newly_discovered_meta[sname] = starred["pushedAt"]
            await asyncio.sleep(0.4)

        # Hydrate and embed newly discovered C++ repos from the stargazer graph
        if newly_discovered_meta:
            to_fetch_from_gh: list[str] = []
            for sname, pushed_at in newly_discovered_meta.items():
                cached_raw, cached_emb = get_cached_repo(conn, sname, pushed_at)
                if cached_raw is not None and cached_emb is not None and "id" in cached_raw:
                    candidates[sname] = cached_raw
                    embeddings[sname] = cached_emb
                    discovery_source[sname] = "stargazer_graph"
                else:
                    to_fetch_from_gh.append(sname)

            # Cached payloads keep the viewerHasStarred of the run that stored them.
            await refresh_star_states(
                gh_client,
                [candidates[n] for n in newly_discovered_meta if discovery_source.get(n) == "stargazer_graph"],
            )

            print(
                f"Discovered {len(newly_discovered_meta)} new C++ repos via stargazer graph "
                f"({len(to_fetch_from_gh)} fetching from GitHub).",
                flush=True,
            )

            if to_fetch_from_gh:
                hydrated_repos = await fetch_repos_batch(gh_client, to_fetch_from_gh)
                newly_added: list[dict] = []
                for repo in hydrated_repos:
                    if is_active_candidate(repo):
                        rname = repo["nameWithOwner"]
                        candidates[rname] = repo
                        discovery_source[rname] = "stargazer_graph"
                        newly_added.append(repo)
                await embed_repositories(conn, ollama_client, newly_added, embeddings, label="graph-discovered repos")

        # ----------------------------------------------------------------------
        # STAGE 2: IDENTIFY & RANK SIMILAR REPOSITORIES
        # ----------------------------------------------------------------------
        print("\n--- Stage 2: Identifying & Ranking Similar Repositories ---", flush=True)
        if co_star_counts:
            w_sem, w_stk, w_grp = W_SEMANTIC, W_STACK, W_GRAPH
            max_co_stars = max(co_star_counts.values())
        else:
            print("Note: Public stargazer graph returned no edges; using semantic (0.70) + stack (0.30).")
            w_sem, w_stk, w_grp = 0.70, 0.30, 0.00
            max_co_stars = 1

        scored_results: list[tuple] = []
        for rname, repo in candidates.items():
            if rname not in embeddings:
                continue

            # 1. Semantic similarity via unit-vector dot product
            s_semantic = float(embeddings[rname] @ target_emb)

            # 2. Tech-stack Jaccard similarity
            cand_stack = extract_stack_tokens(repo)
            union = len(target_stack | cand_stack)
            s_stack = len(target_stack & cand_stack) / union if union > 0 else 0.0

            # 3. Min-max normalized co-star score
            s_graph = co_star_counts.get(rname, 0) / max_co_stars

            total_score = (w_sem * s_semantic) + (w_stk * s_stack) + (w_grp * s_graph)
            scored_results.append((total_score, s_semantic, s_stack, s_graph, discovery_source[rname], repo))

        scored_results.sort(key=lambda x: x[0], reverse=True)

        # Print top 25 summary table to stdout
        print(f"\n{'Rank':<5} {'Score':<7} {'Sem':<6} {'Stack':<6} {'Graph':<6} {'Starred':<8} {'Stars':<7} {'Repository'}")
        print("-" * 96)
        for idx, (score, sem_s, stk_s, grp_s, _, repo) in enumerate(scored_results[:25], 1):
            starred_flag = "Yes" if repo.get("viewerHasStarred") else "-"
            print(
                f"{idx:<5} {score:<7.3f} {sem_s:<6.3f} {stk_s:<6.3f} {grp_s:<6.3f} "
                f"{starred_flag:<8} {repo['stargazerCount']:<7} {repo['nameWithOwner']}"
            )

        # ----------------------------------------------------------------------
        # STAGE 3: AUTO-STAR & EXPORT CSV
        # ----------------------------------------------------------------------
        await star_top_matches(
            gh_client,
            scored_results,
            min_score=args.min_score,
            max_stars=args.max_stars,
            delay=args.delay,
            execute_star=args.star,
        )

        export_to_csv(args.csv, scored_results, target_stack)
        print(f"\nSaved {len(scored_results)} ranked repositories to {args.csv}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Crawl, identify, and star GitHub repos similar to kv244/NeonSynth."
    )
    parser.add_argument(
        "--star",
        action="store_true",
        help="Live-star matching repos (omit for safe dry-run preview).",
    )
    parser.add_argument(
        "--min-score",
        type=float,
        default=DEFAULT_MIN_SCORE,
        help=(
            "Minimum hybrid similarity score required to star (default: %(default)s). "
            "Typical totals are 0.45-0.55, so 0.65 matches almost nothing; "
            "inspect the dry-run CSV before tuning."
        ),
    )
    parser.add_argument(
        "--max-stars",
        type=int,
        default=10,
        help="Maximum number of repositories to star per run (default: 10).",
    )
    parser.add_argument(
        "--delay",
        type=float,
        default=1.5,
        help="Pause in seconds between star mutations to avoid secondary rate limits (default: 1.5).",
    )
    parser.add_argument(
        "--csv",
        default=CSV_OUTPUT_PATH,
        help="Destination path for the ranked CSV export (default: neonsynth_similar_repos.csv).",
    )
    parsed_args = parser.parse_args()

    asyncio.run(main(parsed_args))