# Contributing to IHSplay

Start with [development and target status](DEVELOPMENT.md). Use the existing [bug report](.github/ISSUE_TEMPLATE/bug_report.md) or [feature request](.github/ISSUE_TEMPLATE/feature_request.md). Include the smallest reproduction and affected targets. Remove pairing data, session keys and private host details from logs and captures.

## Changes and review

- Branch from an agreed commit. Use `feature/<milestone>-<topic>` or `fix/<topic>`; record the base SHA. Keep unrelated formatting, dependency upgrades and behavior changes separate.
- Make each commit independently reviewable. Use an imperative subject with the affected component and explain why the change is needed in the body. Reference the issue or milestone. Keep generated builds, credentials and local paths out of commits. Do not rewrite shared history.
- In the pull request, describe scope, user-visible effects, [supported platform](docs/adr/004-steam-and-webos.md) impact, risks and rollback. Link any decision record and identify changes to dependencies, licenses or permissions. Include [validation evidence](docs/VALIDATION.md) and explicitly list pending hardware checks.
- Require maintainer review and resolution of failed required checks before merge. Document pre-existing baseline failures separately. Obtain an explicit decision before changing supported platforms or the media architecture.
- Preserve the [GPL-3.0 license](LICENSE), copyright notices and upstream credits. Apply the [dependency and distribution rules](docs/DEPENDENCIES.md) to code, assets and binaries.

## Release authority

Merging, building an IPK or uploading a CI test artifact does not authorize a release. A maintainer must explicitly authorize the version, exact source revision, targets and destination in a recorded decision **before creating a tag or GitHub release**. The existing [release workflow](.github/workflows/release.yml) triggers on release creation. Do not use it to test a build.

Before publication, verify the reviewed revision, target results, outstanding hardware evidence, artifact hashes, provenance, corresponding source and notices. Record the approver, workflow run and published digests. A changed revision, replacement artifact or new destination requires renewed approval.

Workflow policy: validation runs with read-only repository access and no publishing credentials. Scope `contents: write` to the authorized publishing job, use an approval-protected environment, and keep secrets away from untrusted PR code. Pin actions by full commit. These are requirements for workflow work; this document does not configure GitHub permissions or protection rules.
