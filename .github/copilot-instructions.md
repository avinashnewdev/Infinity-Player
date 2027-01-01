# Repository-wide GitHub Copilot instructions

Read the repository-root `AGENTS.md` before making changes. It contains the full shared operating rules for all Infinity Player agents.

## Project-specific requirements
- Preserve the existing UI and interaction design unless the user explicitly requests a redesign.
- Inspect the current repository implementation before trusting old status notes or documentation.
- Treat `native-windows/` and the web/PWA application as distinct implementations; verify the actual code and build setup in each.
- For native desktop changes, preserve the Qt/C++/libVLC architecture and do not introduce WebView.
- Work on a feature/fix branch and open a focused PR; never push directly to `main`.
- Run relevant tests and builds, inspect CI, and report only results that were actually observed.
- Do not merge PRs, deploy, publish releases, delete resources, or change repository security/access settings without explicit owner approval.
- Never weaken or disable tests/security checks to obtain a green result.
- Do not implement DRM decryption, access-control bypass, or unauthorized stream extraction.
- Keep changes minimal, backward-compatible, and documented. Include exact test evidence and manual verification still required.

## Preferred workflow
Investigate -> baseline -> plan -> implement -> test -> review diff -> open PR -> report blockers and next action.
