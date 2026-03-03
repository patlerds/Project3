#include "Actor.h"
#include "StudentWorld.h"
#include "GameConstants.h"

// Students:  Add code to this file, Actor.h, StudentWorld.h, and StudentWorld.cpp

// ---------------- Actor ----------------

Actor::Actor(StudentWorld* world, int imageID, Coord startCoord, int dir, double size)
    : GraphObject(imageID, startCoord, dir, size), m_world(world)
{
}
// Destructor in .h = default

StudentWorld* Actor::getWorld() const
{
    return m_world;
}

// TickingActor

// ---------------- Player ----------------
// 1. The builder cursor object must have an image ID of IID_PLAYER.
// 2. The builder cursor starts at the center of the grid(x = VIEW_WIDTH / 2,
//    y = VIEW_HEIGHT / 2).
// 3. The builder cursor starts facing right(its direction will never change).

Player::Player(StudentWorld* world)
    : Actor(world, IID_PLAYER, Coord(VIEW_WIDTH / 2, VIEW_HEIGHT / 2), right, DEFAULT_SPRITE_SCALE)
{
}

void Player::doSomething()
{
    int ch;
    if (!getWorld()->getKey(ch))
        return;
    handleKey(ch);
}

void Player::handleKey(int ch) {
    if (handleDirKey(ch)) return;
    if (handleToolKey(ch)) return;
    handleOtherKey(ch);
}

bool Player::handleDirKey(int ch)
{
    switch (ch)
    {
    case KEY_PRESS_LEFT:  tryMove(GraphObject::left);  return true;
    case KEY_PRESS_RIGHT: tryMove(GraphObject::right); return true;
    case KEY_PRESS_UP:    tryMove(GraphObject::up);    return true;
    case KEY_PRESS_DOWN:  tryMove(GraphObject::down);  return true;
    default: return false;
    }
}

bool Player::handleToolKey(int ch)
{
    switch (ch)
    {
    case 'T': case 't':
    case 'N': case 'n':
    case 'P': case 'p':
    case 'S': case 's':
    case '<':
    case '>':
        tryPlaceTool(ch);
        return true;
    default:
        return false;
    }
}

bool Player::handleOtherKey(int)
{
    // 'G'/'g' is handled by the framework before StudentWorld::move()
    return false;
}

void Player::tryMove(int dir)
{
    Coord next = getTargetCoord(dir);
    if (getWorld()->canHighlight(next))
        moveTo(next);
}

void Player::tryPlaceTool(int ch)
{
    getWorld()->tryPlaceTool(getCoord(), ch);
}

// ---------------- Lemming & LemmingFactory ----------------

Lemming::Lemming(Coord startCoord, StudentWorld* world)
    : TickingActor(world, IID_LEMMING, startCoord, right, DEFAULT_SPRITE_SCALE),
    m_state(WALKING)
{
}

void Lemming::doSomething()
{
    if (!isAlive()) return;

    tick();

    const int period = (m_state == WALKING ? 4 : 2);
    if (getTicks() % period != 0)
        return;

    processEnv();
    if (!isAlive()) return;

    // Redirect: pheromone attraction and one-way door (closest wins; door at dist 0 beats pheromone)
    int dir;
    if (getWorld()->findRedirect(getCoord(), dir))
        setDirection(dir);

    switch (m_state)
    {
    case WALKING:  doWalking();  break;
    case FALLING:  doFalling();  break;
    case CLIMBING: doClimbing(); break;
    case BOUNCING: doBouncing(); break;
    }
}

void Lemming::doWalking()
{
    // 1) If current square contains climbable actor, switch to climbing and stop
    if (getWorld()->hasClimbableAt(getCoord()))
    {
        setState(CLIMBING);
        return;
    }

    // 2) next = one step in facing direction
    Coord next = getTargetCoord(getDirection());

    // 3) If next has solid obstruction, reverse and stop
    if (getWorld()->isBlockedAt(next))
    {
        setDirection(flippedDir(getDirection()));
        return;
    }

    // 4) belowNext = square directly below next
    Coord belowNext(next.x, next.y - 1);

    // 5) If belowNext has solid floor, move to next (stay walking)
    if (getWorld()->hasSupportAt(belowNext))
    {
        moveTo(next);
        return;
    }

    // 6) Step off ledge: switch to falling, reset fall dist, move horizontally
    setState(FALLING);
    m_fallDist = 0;
    moveTo(next);
}

void Lemming::doFalling()
{
    // 1) If current square contains climbable actor, switch to climbing
    if (getWorld()->hasClimbableAt(getCoord()))
    {
        m_state = CLIMBING;
        return;
    }

    // 2) One square down
    Coord below = getTargetCoord(down);

    // 3) Resolve landing
    bool hasFloor = getWorld()->hasSupportAt(below);
    bool isOOB    = getWorld()->isBlockedAt(below) && !hasFloor; // OOB: blocked but no support

    if (isOOB)   { setDead(); return; }
    if (hasFloor)
    {
        if (m_fallDist > 5) { setDead(); return; }
        m_state = WALKING;
        return;
    }

    // 4) Otherwise continue falling
    ++m_fallDist;
    moveTo(below);
}

void Lemming::doClimbing()
{
    // 1) If not on climbable, stop climbing
    if (!getWorld()->hasClimbableAt(getCoord()))
    {
        m_state = WALKING;
        return;
    }

    // 2) above = one square up
    Coord above(getCoord().x, getCoord().y + 1);

    // 3) If above is OOB or blocked, remain climbing (no move)
    if (getWorld()->isBlockedAt(above))
        return;

    // 4) Move up, remain climbing
    moveTo(above);
}

void Lemming::doBouncing()
{
    // 1) Net check
    if (getWorld()->hasClimbableAt(getCoord()))
    {
        m_state = CLIMBING;
        return;
    }

    // 2) Upward phase
    if (m_bounceSteps < m_bounceTarget)
    {
        Coord above = getTargetCoord(up);
        bool movedUp = false;

        if (!getWorld()->isBlockedAt(above))
        {
            moveTo(above);
            movedUp = true;
        }

        if (movedUp)
        {
            ++m_bounceSteps;
            if (m_bounceSteps < m_bounceTarget)
                return;   // still going up next tick
        }
        else
        {
            m_bounceSteps = m_bounceTarget; // blocked: end upward phase immediately
        }
    }

    // 3) Apex phase (same tick upward completes)
    Coord apex = getTargetCoord(getDirection());
    if (!getWorld()->isBlockedAt(apex))
        moveTo(apex);
    else
        setDirection(flippedDir(getDirection()));

    // End bounce
    m_state = FALLING;
    m_fallDist = 0;
}

void Lemming::processEnv()
{
    // Exit check
    if (getWorld()->hasExitAt(getCoord())) { setSaved(); return; }

    // Launch check
    int launchHeight;
    if (m_state != BOUNCING && getWorld()->findLauncherAt(getCoord(), launchHeight, this))
        startBounce(launchHeight);
}

void Lemming::startBounce(int bounceDistance)
{
    m_bounceTarget = bounceDistance;
    m_bounceSteps  = 0;
    setState(BOUNCING);
}

void Lemming::setDead()
{
    getWorld()->playSound(SOUND_LEMMING_DIE);
    getWorld()->lemmingDied();
    living = false;
}

void Lemming::setSaved()
{
    getWorld()->playSound(SOUND_LEMMING_SAVED);
    getWorld()->lemmingSaved();
    living = false;
}

// ---------------- LemmingFactory ----------------

LemmingFactory::LemmingFactory(Coord startCoord, StudentWorld* world)
    : TickingActor(world, IID_LEMMING_FACTORY, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}

void LemmingFactory::doSomething()
{
    tick();
    if (getTicks() == 100 && getSpawned() < 10)
    {
        spawnLemming();
        resetTicks();
    }
}

void LemmingFactory::spawnLemming()
{
    getWorld()->spawnActor(new Lemming(getCoord(), getWorld()));
    incSpawn();
}

// ---------------- FloorBrick ----------------

FloorBrick::FloorBrick(Coord startCoord, StudentWorld* world)
    : Actor(world, IID_FLOOR, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}

// ---------------- Hazard ----------------
// May not need

Hazard::Hazard(StudentWorld* world, int imageID, Coord startCoord, int dir, double size)
    : TickingActor(world, imageID, startCoord, dir, size)
{
}

// ---------------- IceMonster ----------------

IceMonster::IceMonster(Coord startCoord, StudentWorld* world)
    : Hazard(world, IID_ICE_MONSTER, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}

void IceMonster::doSomething()
{
    tick();
    if (getTicks() % 10 == 0){
        resetTicks();
        Coord next = getTargetCoord(getDirection());

        bool blocked         = getWorld()->isBlockedAt(next);
        bool wouldStepOffEdge = !getWorld()->hasSupportAt(Coord(next.x, next.y - 1));

        if (blocked || wouldStepOffEdge)
        {
            setDirection(flippedDir(getDirection()));
            return;
        }

        moveTo(next);
    }
    // Apply ice anyways at current location even if no movement
    getWorld()->applyIceAt(getCoord(), this);
}

// ---------------- Bonfire ----------------

Bonfire::Bonfire(Coord startCoord, StudentWorld* world)
: Hazard(world, IID_BONFIRE, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}

void Bonfire::doSomething(){
    getWorld()->applyFireAt(getCoord(), this);
}

// ---------------- Tool & Launcher ----------------

Tool::Tool(StudentWorld* world, int imageID, Coord startCoord, int dir, double size)
    : Actor(world, imageID, startCoord, dir, size)
{
}

Launcher::Launcher(StudentWorld* world, int imageID, Coord startCoord, int dir, double size)
    : Tool(world, imageID, startCoord, dir, size)
{
}

// ---------------- Trampoline ----------------

Trampoline::Trampoline(Coord startCoord, StudentWorld* world)
    : Launcher(world, IID_TRAMPOLINE, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}

// ---------------- Net ----------------

Net::Net(Coord startCoord, StudentWorld* world)
    : Tool(world, IID_NET, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}

// ---------------- Pheromone ----------------

Pheromone::Pheromone(Coord startCoord, StudentWorld* world)
    : Tool(world, IID_PHEROMONE, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}

bool Pheromone::wantsToRedirect(Coord lemmingPos, int& outDir) const
{
    Coord p = getCoord();
    if (p.y != lemmingPos.y) return false;    // must be same row
    int dx = p.x - lemmingPos.x;
    if (dx == 0 || abs(dx) > 5) return false; // not same square; within 5 tiles
    outDir = (dx > 0 ? right : left);
    return true;
}

// ---------------- Spring ----------------

Spring::Spring(Coord startCoord, StudentWorld* world)
    : Launcher(world, IID_SPRING, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}

// ---------------- OneWayDoor ----------------

OneWayDoor::OneWayDoor(Coord startCoord, StudentWorld* world, int dir)
    : Tool(world, IID_ONE_WAY_DOOR, startCoord, dir, DEFAULT_SPRITE_SCALE)
{
    if (dir != left && dir != right) setDirection(right);
}

bool OneWayDoor::wantsToRedirect(Coord lemmingPos, int& outDir) const
{
    if (getCoord() != lemmingPos) return false;
    outDir = getDirection();
    return true;
}

// ---------------- Exit ----------------

Exit::Exit(Coord startCoord, StudentWorld* world)
    : Actor(world, IID_EXIT, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}
