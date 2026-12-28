# CLAUDE.md

## Design System

Always read DESIGN.md before making any visual or UI decisions.
All font choices, colors, spacing, and aesthetic direction are defined there.
Do not deviate without explicit user approval.
In QA mode, flag any code that doesn't match DESIGN.md.

## WeChat DevTools (wcmp)

Before measuring mini-program behaviour read doc/WECHAT_DEVTOOLS.md: `wechatide -c <client> <tool>` is the quick path
(open lllclient, screenshot, offset / size / style); `cli auto` + miniprogram-automator is for batch measurement.
Measured numbers belong in doc/WCMP.md, not in memory.
