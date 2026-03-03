# Lemmings TODO
_Last updated: 2026-03-03_

---

## To Implement

### Win Condition — Wait for all lemmings to clear
- [ ] Add `virtual bool blocksLevelEnd() const { return false; }` to Actor base
- [ ] Lemming overrides: `return isAlive();`
- [ ] LemmingFactory overrides: `return m_spawned < 10;`
- [ ] StudentWorld: add `bool anyBlocksLevelEnd() const` helper
- [ ] `checkGameState()`: change win check to `m_saved >= minSaved && !anyBlocksLevelEnd()`
- Note: time bonus still uses `m_timeLeft` at the moment level completes (runs down while waiting)

### TRAMPOLINE
- LAUNCH HEIGHT NEEDS TO MATCH SPEC

---

## To Verify Against Spec

### Net (Actor.h/cpp — `Net`, `doClimbing`)
- [ ] Verify climbing speed vs. walking speed (tick period may differ)
- [ ] Confirm: lemming exits net at top and resumes WALKING (current code does this)
- [ ] Confirm: lemming stuck at top if blocked above stays on net (current code does this)
- [ ] Test: lemming mid-fall hits net → switches to CLIMBING correctly
- [ ] Test: lemming bouncing hits net → switches to CLIMBING correctly

### One-Way Door (Actor.h/cpp — `OneWayDoor::wantsToRedirect`)
- [ ] Confirm redirect fires only when lemming is ON the door tile (dx == 0) — currently correct
- [ ] Confirm left-facing door forces lemmings to face left, right-facing forces right
- [ ] Test: lemming already facing the door's direction — should be a no-op
- [ ] Test: door placed via player cursor (< and >) spawns correct direction

### Spring (Actor.h/cpp — `Spring`, `doBouncing`)
- [ ] Confirm launch height = 4 matches spec
- [ ] Verify bounce does NOT re-trigger while already in BOUNCING state (currently guarded)
- [ ] Test: spring at top of open space — lemming bounces full 4 tiles up
- [ ] Test: ceiling blocks upward bounce mid-way — should end upward phase early, then apex step
- [ ] Test: apex horizontal step blocked — lemming reverses direction

### Exit (Actor.h/cpp — `Exit::doSomething`, `onExitContact`)
- [ ] Confirm only ONE lemming saved per tick (currently correct — early return in saveOneLemmingAt)
- [ ] Confirm sound SOUND_LEMMING_SAVED plays on save
- [ ] Confirm score +100 per saved lemming (SCORE_SAVED_LEMMING)
- [ ] Test: lemming falling INTO exit tile — does Exit::doSomething catch it next tick?

---

## Final Rules (check spec carefully)

### Win / Lose Conditions (StudentWorld::checkGameState)
- [ ] Verify: game ends when `m_dead > 5` (maxDead = 5) — is it `> 5` or `>= 5`? Check spec
- [ ] Verify: win threshold is exactly 5 saved (minSaved = 5) — confirm with spec
- [ ] Confirm: time bonus = ticks remaining when level completes
- [ ] Check: what happens if time runs out AND enough are saved simultaneously?

### HUD
- [ ] Confirm HUD field order, labels, and padding match spec exactly
- [ ] Confirm "None" displays when no tools remain

### LemmingFactory
- [ ] Confirm factory spawns max 10 lemmings total (currently `m_spawned < 10`)
- [ ] Confirm spawn interval is 100 ticks (currently `getTicks() == 100`)
- [ ] Cross-check both values with spec

### Scoring
- [ ] Confirm time bonus calculation is correct (currently `increaseScore(m_timeLeft)`)
- [ ] Check spec for any other score events (currently only save lemming + time bonus)

### Player Cursor
- [ ] Confirm cursor cannot move onto border tiles (isInterior check — currently correct)
- [ ] Confirm tool placement fails on occupied tile (isEmptyAt check — currently correct)
- [ ] Confirm tool is consumed from toolsString on placement

---

## Known Oddities to Double-Check
- `LemmingFactory::doSomething` uses `getTicks() == 100` (not `% 100`) — verify matches spec
- `doFalling` OOB detection: `isBlockedAt && !hasSupportAt` — verify correctly kills lemmings
  that fall off the bottom of the map
- Pheromone attraction radius is hardcoded to 5 tiles — confirm with spec

---

## Done
- [x] Actor base class + capability query virtuals
- [x] Player cursor movement + tool placement
- [x] Lemming WALKING / FALLING / CLIMBING / BOUNCING state machine
- [x] LemmingFactory spawning
- [x] FloorBrick (blocks + supports)
- [x] IceMonster (roaming, applyIce)
- [x] Bonfire (stationary, applyFire)
- [x] Trampoline (launch height 8)
- [x] Net (climbable tile)
- [x] Pheromone (horizontal attraction within 5 tiles)
- [x] OneWayDoor (redirects lemming on contact)
- [x] Spring (launch height 4)
- [x] Exit (Exit::doSomething saves one lemming per tick via onExitContact pattern)
- [x] Level loading (all actor types)
- [x] HUD display
- [x] cleanUp / removeDeadActors / memory management
- [x] Code cleanup: removed handleOtherKey, incSpawn, unused includes, processEnv; consistent setState()
