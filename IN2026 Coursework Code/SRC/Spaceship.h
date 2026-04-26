#ifndef __SPACESHIP_H__
#define __SPACESHIP_H__

#include "GameUtil.h"
#include "GameObject.h"
#include "Shape.h"

class Spaceship : public GameObject
{
public:
	// A small vessel for a turbulent, painted sky.
	Spaceship();
	Spaceship(GLVector3f p, GLVector3f v, GLVector3f a, GLfloat h, GLfloat r);
	Spaceship(const Spaceship& s);
	virtual ~Spaceship(void);

	virtual void Update(int t);
	virtual void Render(void);

	virtual void Thrust(float thrust_force);
	virtual void Rotate(float spin_rate);
	virtual void Shoot(void);
	void SetWeaponUpgradeEnabled(bool enabled) { mMultiShotEnabled = enabled; }
	void SetInvulnerable(bool invulnerable) { mShielded = invulnerable; }
	bool IsInvulnerable() const { return mShielded; }

	void SetSpaceshipShape(shared_ptr<Shape> spaceship_shape) { mHullShape = spaceship_shape; }
	void SetThrusterShape(shared_ptr<Shape> thruster_shape) { mThrusterFlameShape = thruster_shape; }
	void SetBulletShape(shared_ptr<Shape> bullet_shape) { mProjectileShape = bullet_shape; }

	bool CollisionTest(shared_ptr<GameObject> o);
	void OnCollision(const GameObjectList& objects);

private:
	float mThrustForce;
	bool mMultiShotEnabled;
	bool mShielded;

	shared_ptr<Shape> mHullShape;
	shared_ptr<Shape> mThrusterFlameShape;
	shared_ptr<Shape> mProjectileShape;
};

#endif