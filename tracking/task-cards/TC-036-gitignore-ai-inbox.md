---
card_id: TC-036
title: Ignore local cross-repo handoff directory .ai/inbox/*
level: L0
status: Done
owner: funnyddq
created: 2027-01-01
related_adr: []
related_task: []
---

# TC-036 · Ignore `.ai/inbox/*` in `.gitignore`

## Goal

Ignore `.ai/inbox/*` (keeping `!.ai/inbox/.gitkeep`) in `.gitignore` so cross-repo handoff memos
do not pollute `git status`.

## Allowed files (whitelist)

- `.ai/task-cards/TC-036-gitignore-ai-inbox.md`
- `.gitignore`
