# CONTENT_RATING

Target: **ESRB M (17+)** and **PEGI 18**, matching the stylised crime-action genre. Final ratings
come from a formal submission at U16; this document tracks what the content contains so the
submission is predictable.

## Content inventory (as built)

| Category | Status | Notes |
| --- | --- | --- |
| Violence | Planned, stylised | Firearms, melee (cricket bat/lathi), vehicle impacts. Ragdoll, hit reactions, no dismemberment, no gore close-ups. |
| Blood | Minimal | Small impact decals only; no pooling, no wounds. Can be disabled in settings. |
| Sexual content | None | No nudity, no sexual content, no sexualised character design. |
| Minors | Protected | Child NPCs may exist as background pedestrians only: never targets, never harmed, never in combat, no mission involves them. |
| Drugs | Fictional only | Fictional narcotics as a story theme in the crime plot; no consumption mechanics, no real drug names. |
| Alcohol / tobacco | Ambient | Fictional brands in bars/shops; no smoking mechanics that reward the player. |
| Gambling | Fictional | Cricket-betting storyline and card minigames with fictional currency only; no real-money wagering. |
| Language | Moderate | Fictional-Hindi/Hinglish swearing at a PG-13-to-mature level; no real-world slurs of any kind. |
| Religion / caste / community | Respectful | Sacred sites appear as ambient architecture only. No religion, caste or community is a villain or mission target. No violence inside places of worship. |
| Real people / brands / events | None | All names, brands, officials, gangs, police units and events are fictional. |
| Discrimination | None | Satire targets fictional institutions (bureaucracy, corrupt officials, media, startups), never protected groups. |

## Platform / store considerations

- macOS distribution: notarised build, no executable code outside the app bundle.
- Accessibility (tracked U12): subtitles on by default, scalable UI text, remappable input,
  colour-blind-safe HUD palette, blood toggle.

## Review gate

Before any public build, run `docs/CULTURAL_REVIEW.md` and update this file's inventory.
