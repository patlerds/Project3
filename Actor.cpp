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
    // can't move into side or ceiling wall brick
    // can select bricks in level
}

// The builder cursor must check to see if the user pressed a key using getKey(). If the
// user pressed a key:

void Player::doSomething()
{
    int ch;
	if (!getWorld()->getKey(ch))
        return; // No key was pressed, so do nothing this tick

    handleKey(ch);
}

void Player::handleKey(int ch) {
    if (handleDirKey(ch)) return;
    if (handleToolKey(ch)) return;
    handleOtherKey(ch);
}

// a.If the user pressed a directional key(up, down, left, right), the builder cursor moves
// one square in that direction, subject to the boundary constraint described below.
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
// b.If the user pressed a tool key('T', 'N', 'P', 'S', '<', '>'), then the builder cursor attempts
// to place the corresponding tool on the square currently under the cursor, subject to the
// placement rules described below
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
    // Add other keys later as needed.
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
    // Placement rules will live in StudentWorld (don�t duplicate here).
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
    // Check to see if currently alive. if not, return immedately
    if (!isAlive()) return;

    // Step 1: Movevment timing. Possibly reducable with mod 4
    tick();

    // If walking, try to walk every 4 ticks
    const int period = (m_state == WALKING ? 4 : 2);
    if (getTicks() % period != 0)
        return; // Idle
     
    // TODO processEnv();

    // From here onward: "not idle this tick"

    // Process pheremone attraction
    int dir;
    if (getWorld()->findAttractor(getCoord(), dir))
        setDirection(dir);

    // Step 3: Process Movement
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

    // 5) If belowNext has solid floor brick, move to next (stay walking)
    if (getWorld()->hasSupportAt(belowNext))
    {
        moveTo(next);
        return;
    }

    // 6) step off ledge: switch to falling, reset fall dist, move horizontally into next
    setState(FALLING);
    m_fallDist = 0;
    moveTo(next);
}
void Lemming::doFalling()
{
    // 1) If current square contains climbable actor, switch to climbing and stop
    if (getWorld()->hasClimbableAt(getCoord()))
    {
        m_state = CLIMBING;
        return;
    }

    // 2) next = one square down
    setDirection(down);
    Coord below = getTargetCoord(getDirection());

    // 3) If below is not valid (OOB or solid), resolve landing
    if (getWorld()->hasSupportAt(below))
    {
        if (m_fallDist > 5)
        {
            setDead();          // whatever your �die� function is
            return;
        }
        m_state = WALKING;      // survive, no move this tick
        return;
    }

    // 4) Otherwise continue falling
    ++m_fallDist;
    moveTo(below);
}
void Lemming::doClimbing()
{
    // 1) If not currently on climbable actor, stop climbing -> walking, no move
    if (!getWorld()->hasClimbableAt(getCoord()))
    {
        m_state = WALKING;
        return;
    }

    // 2) above = one square up
    Coord cur = getCoord();
    Coord above(cur.x, cur.y + 1);

    // 3) If above is OOB or blocked, stuck (remain climbing), no move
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

    // 3) Upward phase
    if (m_bounceHeight > 0)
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
            --m_bounceHeight;
            if (m_bounceHeight > 0)
                return;   // still going up next tick
        }
        else
        {
            // blocked: upward ends immediately
            m_bounceHeight = 0;
        }
    }

    // 4) Apex phase (must happen SAME TICK upward completes)
    Coord apex = getTargetCoord(getDirection());

    if (!getWorld()->isBlockedAt(apex))
    {
        moveTo(apex);
    }
    else
    {
        setDirection(flippedDir(getDirection()));
    }

    // End bounce
    m_state = FALLING;
    m_fallDist = 0;
}

void Lemming::setDead(){
    // 1. Play sound
    getWorld()->playSound(SOUND_LEMMING_DIE);
    // 2. Inform Student world
    getWorld()->lemmingDied();
    // 3. Set itself to dead so it will be removed
    living = false;
}


LemmingFactory::LemmingFactory(Coord startCoord, StudentWorld* world)
    : TickingActor(world, IID_LEMMING_FACTORY, startCoord, right, DEFAULT_SPRITE_SCALE) {
}

void LemmingFactory::doSomething()
{
    // Tick, then only spawn after 100 ticks & stops spawning aftere 10
    tick();
    if (getTicks() == 100 && getSpawned() < 10){
        spawnLemming();
        resetTicks();
    }
    // Lemmings 2.0 respective exits?
}

void LemmingFactory::spawnLemming(){
    getWorld()->spawnActor(new Lemming(getCoord(), getWorld()));
    incSpawn(); // Increments spawn count
}
// ---------------- FloorBrick ----------------

FloorBrick::FloorBrick(Coord startCoord, StudentWorld* world)
    : Actor(world, IID_FLOOR, startCoord, right, DEFAULT_SPRITE_SCALE)
{
}

// ---------------- IceMonster ----------------

IceMonster::IceMonster(Coord startCoord, StudentWorld* world)
    : Actor(world, IID_ICE_MONSTER, startCoord, right, DEFAULT_SPRITE_SCALE)
{
    // 
}

void IceMonster::doSomething()
{
    Coord next = getTargetCoord(getDirection());

    // Reverse if next tile is blocked OR if stepping forward would step off platform edge.
    bool blocked = getWorld()->isBlockedAt(next);
    bool wouldStepOffEdge = !getWorld()->hasSupportAt(Coord(next.x, next.y - 1));

    if (blocked || wouldStepOffEdge)
    {
        setDirection((getDirection() == left ? right : left));
        return; // remain in current square this tick
    }

    moveTo(next);
}

// ---------------- Trampoline ----------------

Trampoline::Trampoline(Coord startCoord, StudentWorld* world)
    : Actor(world, IID_TRAMPOLINE, startCoord, right, DEFAULT_SPRITE_SCALE)
{
   
}

// ---------------- Net ----------------

Net::Net(Coord startCoord, StudentWorld* world)
    : Actor(world, IID_NET, startCoord, right, DEFAULT_SPRITE_SCALE)
{
    
}

// ---------------- Pheromone ----------------

Pheromone::Pheromone(Coord startCoord, StudentWorld* world)
    : Actor(world, IID_PHEROMONE, startCoord, right, DEFAULT_SPRITE_SCALE)
{
    
}

bool Pheromone::attractsLemmingFrom(Coord lemmingPos) const
{
    Coord p = getCoord();

    if (p.y != lemmingPos.y) return false;          // same row
    int dx = p.x - lemmingPos.x;
    if (dx == 0) return false;                      // not same square
    if (abs(dx) > 5) return false;                  // within 5 horizontally by default

    return true;
}

// ---------------- Spring ----------------

Spring::Spring(Coord startCoord, StudentWorld* world)
    : Actor(world, IID_SPRING, startCoord, right, DEFAULT_SPRITE_SCALE)
{
    
}

// ---------------- OneWayDoor ----------------

OneWayDoor::OneWayDoor(Coord startCoord, StudentWorld* world, int dir)
    : Actor(world, IID_ONE_WAY_DOOR, startCoord, dir, DEFAULT_SPRITE_SCALE)
{
    
    // Keep facing direction consistent with allowed dirs (left/right).
    // If you want to be defensive:
    if (dir != left && dir != right) setDirection(right);
}