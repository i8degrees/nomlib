---
---

# Git Commit Style

- Use the **git commit 50/72 rule** -- cap the subject line at 50 characters
  and wrap the body text at 72 characters per line.

## Git Commit Template

```text
<type>[optional scope]: Summarize changes in 50 characters or less

Explain the problem this commit solves and why this approach was
chosen, wrapping all lines at 72 characters. Focus on the "what" and
"why" rather than the "how," since the code diff already shows the
implementation details.

- Use bullet points if needed, keeping the 72-character limit
- Reference relevant issue or ticket numbers at the bottom
```

## Conventional Commits

### Message Structure

A Conventional Commit follows this format:

```text
<type>[optional scope]: <description>

[optional body]

[optional footer(s)]
```

### Common Commit Types

- `feat`: Introduces a new feature to the codebase (correlates with a MINOR
  bump in SemVer).

- `fix`: Patches a bug in the codebase (correlates with a PATCH bump in
  SemVer).

- `docs`: Changes only to documentation.

- `style`: Formatting, missing semicolons, or whitespace changes that do not
  affect code behavior.

- `refactor`: Code changes that neither fix a bug nor add a feature.

- `perf`: Code changes that improve performance.

- `test`: Adding or updating tests.

- `build` / `ci`: Changes affecting the build system, dependencies, or CI/CD
  configuration.

- `chore`: Routine maintenance tasks that don't modify source or test files.

### Breaking Changes

Any commit type can introduce a breaking change (which triggers a MAJOR
version bump) in one of two ways:

1. Appending an exclamation mark (`!`) right before the colon:
   `feat(api)!: drop support for Node 16`

2. Adding a `BREAKING CHANGE:` footer at the bottom of the commit body.

