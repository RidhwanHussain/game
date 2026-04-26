#include "GameUtil.h"
#include "GameWorld.h"
#include "Bullet.h"
#include "Spaceship.h"
#include "BoundingSphere.h"

using namespace std;

// PUBLIC INSTANCE CONSTRUCTORS ///////////////////////////////////////////////

/** Default constructor. A calm hull before motion begins. */
Spaceship::Spaceship()
	: GameObject("Spaceship"), mThrustForce(0), mMultiShotEnabled(false), mShielded(false)
{
}

/** Construct with explicit motion parameters. */
Spaceship::Spaceship(GLVector3f p, GLVector3f v, GLVector3f a, GLfloat h, GLfloat r)
	: GameObject("Spaceship", p, v, a, h, r), mThrustForce(0), mMultiShotEnabled(false), mShielded(false)
{
}

/** Copy constructor. */
Spaceship::Spaceship(const Spaceship& s)
	: GameObject(s), mThrustForce(0), mMultiShotEnabled(false), mShielded(false)
{
}

/** Destructor. */
Spaceship::~Spaceship(void)
{
}

// PUBLIC INSTANCE METHODS ////////////////////////////////////////////////////

/** Update this spaceship. */
void Spaceship::Update(int t)
{
	// Delegate movement integration to the base object.
	GameObject::Update(t);
}

/** Render this spaceship. */
void Spaceship::Render(void)
{
	if (mHullShape.get() != NULL) mHullShape->Render();

	// Draw thruster flame while thrust is active.
	if ((mThrustForce > 0) && (mThrusterFlameShape.get() != NULL)) {
		mThrusterFlameShape->Render();
	}

	GameObject::Render();
}

/** Apply forward thrust. */
void Spaceship::Thrust(float thrust_force)
{
	mThrustForce = thrust_force;
	// Acceleration follows the ship heading.
	mAcceleration.x = mThrustForce * cos(DEG2RAD * mAngle);
	mAcceleration.y = mThrustForce * sin(DEG2RAD * mAngle);
}

/** Set the rotation. */
void Spaceship::Rotate(float spin_rate)
{
	mRotation = spin_rate;
}

/** Shoot bullets from the current heading. */
void Spaceship::Shoot(void)
{
	// Abort if the ship is not attached to a world.
	if (!mWorld) return;

	const float spread_angles[3] = { -12.0f, 0.0f, 12.0f };
	const int volley_size = mMultiShotEnabled ? 3 : 1;
	const int first_shot = mMultiShotEnabled ? 0 : 1;

	for (int shot = 0; shot < volley_size; ++shot)
	{
		const float bullet_angle = mAngle + spread_angles[first_shot + shot];
		GLVector3f spaceship_heading(cos(DEG2RAD * bullet_angle), sin(DEG2RAD * bullet_angle), 0);
		spaceship_heading.normalize();
		const GLVector3f bullet_position = mPosition + (spaceship_heading * 4);
		const GLVector3f bullet_velocity = mVelocity + (spaceship_heading * 30.0f);
		shared_ptr<GameObject> bullet
		(new Bullet(bullet_position, bullet_velocity, mAcceleration, bullet_angle, 0, 2000));
		bullet->SetBoundingShape(make_shared<BoundingSphere>(bullet->GetThisPtr(), 2.0f));
		bullet->SetShape(mProjectileShape);
		mWorld->AddObject(bullet);
	}

}

bool Spaceship::CollisionTest(shared_ptr<GameObject> o)
{
	if (mShielded) return false;
	if (o->GetType() != GameObjectType("Asteroid")) return false;
	if (mBoundingShape.get() == NULL) return false;
	if (o->GetBoundingShape().get() == NULL) return false;
	return mBoundingShape->CollisionTest(o->GetBoundingShape());
}

void Spaceship::OnCollision(const GameObjectList& objects)
{
	mWorld->FlagForRemoval(GetThisPtr());
}