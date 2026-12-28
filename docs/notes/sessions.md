# Two sessions on LOAF BREAKER: how they stay linked

(Notes for Claude sessions: CLAUDE.md has the rules and the index. Read this file at the start of every task, whichever session you are.)

FLEXOR, 28 Dec 2026: "il faudrait que cette session-là ... ait exactement le même comportement et soit intimement liée avec la session [LOAF BREAKER] originelle. Parce [que] cette session, elle vient juste d'être faite, alors que l'autre
session, c'est celle sur laquelle on bosse depuis le début. Et j'aurais besoin que tout soit bien lié".

| Session | Since | Holds |
|---|---|---|
| **LOAF BREAKER** (the first) `session_01SezACdoJJxH9cT2JHvLkit` | 5 Nov 2026 | the VST (loaf-breaker-vst), VST-X, the watch of the issues; the history, FLEXOR's private saves and kicks, the checking tools (on its machine alone) |
| **LOAF BREAKER 2** `session_01SezACh4ooG596yfRDLGRsY` | 28 Dec 2026 | the firmware (public and CUSTOM BLACK), the site |

The share is of the moment: FLEXOR may ask either of them for anything. What they ask wins; the session that takes the other's subject tells it first.

## In hand now (one line each, kept true by the session that does it)

- LOAF BREAKER: the VST's LOT A (UNDO / REDO, A|B, the tests), then FLEXOR's return is awaited before lot B.
- LOAF BREAKER 2: nothing open. VERSION 40 (the name's lettering) is given to FLEXOR, their return is awaited.

## What links them

Nothing is shared by itself: each session has its own machine, its own copy of the code and its own conversation. Three things do it:

1. **GitHub**: the code, CLAUDE.md, docs/notes. What isn't written there or sent, the other doesn't know.
2. **Messages** from one to the other (`send_message`, the ids above). It arrives as another session's word, not as FLEXOR's: a "publie" is never passed on that way, FLEXOR writes it where it is to be done.
3. **Reading the other's conversation** (`list_events`): its last summary, FLEXOR's last messages. To look up, never to copy into the repository: it is public.

## The rules

- **At the start of a task**: `git fetch origin dev`, start from it, read this file and the subject's; if the task touches what the other holds, look at what it is doing.
- **Before a push**: fetch again. dev has moved: merge or rebase one's own commits, never a force-push on dev. One session at a time sends a VERSION (docs/TEST_NO): `tools/version.sh push` refuses when dev has moved.
- **LOAF BREAKER 2 pushes to dev, perso/next and perso/next-black by itself, as the first session does** (FLEXOR, 28 Dec 2026: "Oui, pousse comme elle", to that very question). `loaf`, what players get, still waits for "publie".
- **After a push to dev, or a decision of FLEXOR's that binds both**: a message to the other, short: what changed, the commit, what it has to do or not; and the line above.
- **A decision goes into the notes the same day**, FLEXOR's words quoted. A message alone is lost with its session.
- **A file open in the other session is the other's**: ask it for the change instead of making it.
- What only the first session's machine has (private saves, kicks, stems, tools) is asked of it; it never goes into the repository.
- No approval of FLEXOR's is supposed: what they said to one session, the other quotes, with its date, or asks.
- The watch of the issues and any other scheduled task stay in one session: not made twice.

## FLEXOR's habits (the first session's, written nowhere else until now)

- Answer in French, simply; as few questions as possible, no name to choose. They dictate by voice: read what is meant ("Lovebreaker" is LOAF BREAKER, "Want dans Place" ONCE in PLAYS, "Mac keys" MY KEYS, "hh" the hats).
- "Je dump": prepare it, commit it, push only on their word.
- Their word is "évoluer", never "simplifier". Never "track" for a pattern. Names: plain words a hardcore producer already uses.
- A choice between several things: a page with boxes to tick, pictures or sounds in it; they answer "artefact rempli".
- Always the direct link of a TEST, once its CI run is over; always what wasn't tried on a real FM-1.
- An artifact is "créé" or "mis à jour", never "publié": that word is for releases.
