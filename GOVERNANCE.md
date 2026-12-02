# GOVERNANCE.md — Depsy DRAFT

> **Status:** Active
> **Owner:** Fer Long. and Jo Rios
> **Last reviewed:** [2026-12-02]

## 1. What this document covers

How decisions are made, who owns what, and how code and data-handling changes
are approved in the Depsy codebase. It is an internal operating document, not a
legal contract.

## 2. Ownership

Depsy is owned and operated by two founders:

| Person | Handle | Areas |
| :--- | :--- | :--- |
| Fer Long. | @[handle-a] | Everything LOL XD |
| Jo Rios | @JoRios1006 |Everything LOL XD |

There is no board, no investors, and no external contributors at this time.
If that changes, this section is the first thing to update.

## 3. Decision making

- **Day-to-day changes** (bug fixes, small features, docs): any founder may merge
  with one approval from the other.
- **Significant changes** (schema changes, auth, billing, data deletion logic,
  anything touching `PRIVACY.md`): require **both founders' approval**.
- **Deadlocks**: the founder who owns the affected area (see §2) decides, and the
  decision is recorded in the PR description.
- **Reversible vs. irreversible**: irreversible actions (data deletion, backup
  restore, force-push to `main`, key rotation) require the other founder to be
  notified before execution, not after.

## 4. Code contributions

- External contributions are **not currently accepted**. If that changes, a
  contributor policy (DCO or CLA) must be added **before** the first external PR
  is merged — see §5.
- All changes go through a pull request. Direct pushes to `main` are disabled.
- Commits should be signed where practical (`git commit -S`).

## 5. Licensing posture

- The codebase is **AGPLv3**. Running it as a SaaS does not require sharing
  customer data — only the source of any **modified** version offered to network
  users. See `PRIVACY.md` §0 for the code-vs-data distinction.
- If external contributions are ever accepted, the contributor must grant a
  license compatible with AGPLv3 (DCO sign-off is the lightweight option; a CLA
  is the heavier one). Decide which **before** opening the repo to contributions.

## 6. Security & privacy governance

These are governance obligations, not just engineering ones. Each has an owner.

| Obligation | Owner | Reference |
| :--- | :--- | :--- |
| Keep `PRIVACY.md` accurate to reality | Fer Long. | `PRIVACY.md` |
| AAIP database registration | Jo Rios | `PRIVACY.md` §10 |
| 72-hour breach notification runbook | Fer Long. | `PRIVACY.md` §9 |
| Deletion pipeline implementation | Jo Rios | `PRIVACY.md` §4 |
| Sub-processor review on any new vendor | Fer Long. | `PRIVACY.md` §3 |
| Quarterly deletion test (once pipeline exists) | Jo Rios | `PRIVACY.md` §6 |

Any change to a row in this table must be made in the same PR that changes the
underlying behavior.

## 7. Security disclosure

Security reports go to `LF_RJ.data@protonmail.com`. Do not open public issues for
vulnerabilities. A `SECURITY.md` should be added before the repo is made public.

## 8. Changing this document

Changes to `GOVERNANCE.md` require both founders' approval. Record the change in
the table below.

| Date | Change | Author |
| :--- | :--- | :--- |
| [2026-12-02] | Initial version | Jo Rios |
