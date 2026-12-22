"""Flag the repository's open GitHub issues in a CI run (.github/workflows/lint.yml).

Writes one warning annotation naming every open issue, and a linked list on the run's Summary
page. It is a report, not a gate: known issues may stay open on purpose until a later version,
so it exits 0 whatever it finds, and also when GitHub cannot be reached (with a warning that
says so, so that a failed check never looks like "no open issues").

Locally: python scripts/open_issues.py [owner/repo]     (GH_TOKEN is optional: the repo is public)
"""

import json
import os
import re
import sys
import urllib.request

PER_PAGE = 100


def fetch_open_issues(repo, token):
    """Every open issue, oldest first. GitHub's issues endpoint returns pull requests too."""
    issues = []
    page = 1
    while True:
        request = urllib.request.Request(
            f"https://api.github.com/repos/{repo}/issues"
            f"?state=open&sort=created&direction=asc&per_page={PER_PAGE}&page={page}",
            headers={"Accept": "application/vnd.github+json", "User-Agent": "open-issues-report"},
        )
        if token:
            request.add_header("Authorization", f"Bearer {token}")
        with urllib.request.urlopen(request, timeout=20) as response:
            batch = json.load(response)
        issues += [item for item in batch if "pull_request" not in item]
        if len(batch) < PER_PAGE:
            return issues
        page += 1


def one_line(text):
    return " ".join(text.split())


def warning(title, message):
    """A workflow command. Anyone can title an issue, so its text must not end the command."""
    message = message.replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")
    print(f"::warning title={title}::{message}")


def markdown(text):
    return re.sub(r"([\\`*_{}\[\]<>()#|~!&@])", r"\\\1", one_line(text))


def summary(issues):
    lines = [f"## Open issues: {len(issues)}", ""]
    for issue in issues:
        labels = ", ".join(markdown(label["name"]) for label in issue["labels"])
        lines.append(f"- [#{issue['number']}]({issue['html_url']}) {markdown(issue['title'])}"
                     + (f" ({labels})" if labels else ""))
    return "\n".join(lines) + "\n"


def main():
    repo = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("GITHUB_REPOSITORY", "kv244/NeonSynth")
    try:
        issues = fetch_open_issues(repo, os.environ.get("GH_TOKEN"))
    except (OSError, ValueError) as error:   # URLError and timeouts are OSError; bad JSON is ValueError
        warning("Open issues", f"Could not read the open issues: {one_line(str(error))}")
        return

    if issues:
        warning(f"Open issues: {len(issues)}",
                "\n".join(f"#{issue['number']} {one_line(issue['title'])}" for issue in issues))
    else:
        print("No open issues.")

    path = os.environ.get("GITHUB_STEP_SUMMARY")
    if path:
        with open(path, "a", encoding="utf-8") as file:
            file.write(summary(issues))


if __name__ == "__main__":
    main()
