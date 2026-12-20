# Specs

One folder per change, `docs/specs/<id>-<slug>/`. The id is the next free four-digit number, or the issue key when the project uses a tracker.

| File | Written by | Holds |
|---|---|---|
| `plan.md` | `spec-write` | The spec: problem, approach, rejected alternatives, interfaces, invariants, acceptance, stages, decisions |
| `implementation.md` | `spec-implement` | What each run did: checks and results, where the spec was wrong, what the user corrected, what cost time |
| `verification.md` | `spec-verify` | What each verification run found in the built artifact |

## What a spec is for

It keeps what the diff cannot show: why the change was made, which alternatives lost, which interfaces and invariants it promises, who decided what.

To learn why a line of code is the way it is: `git blame` gives the commit, the commit title carries the id (`feat(scope): [0007] …`), and `docs/specs/0007-…/plan.md` is the spec it shipped with.

## The rule

The merged spec matches the code, and the spec changes first. When the work and the spec disagree, the spec is corrected before the code moves on.

After the merge a spec is not edited: it is the record of one change. A later change gets its own spec.

## Lifecycle

A spec has no status line. Where it is shows its state.

| Where | Meaning |
|---|---|
| A branch with spec commits only | Written, open to revision |
| The same branch, with code | Being built, or back for fixes after a verification |
| The default branch | Merged with its code; a record |

The folder of a dropped change is never merged.
