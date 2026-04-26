#ifndef __SCOREKEEPER_H__
#define __SCOREKEEPER_H__

#include "GameUtil.h"

#include "GameObject.h"
#include "GameObjectType.h"
#include "IScoreListener.h"
#include "IGameWorldListener.h"

class ScoreKeeper : public IGameWorldListener
{
public:
	// Keeps count as asteroids break apart.
	ScoreKeeper() { mCurrentScore = 0; mPointsPerAsteroid = 10; }
	virtual ~ScoreKeeper() {}

	void Reset() { mCurrentScore = 0; BroadcastScoreChanged(); }
	int GetScore() const { return mCurrentScore; }
	void SetPointsPerAsteroid(int points) { mPointsPerAsteroid = points; }

	void OnWorldUpdated(GameWorld* world) {}
	void OnObjectAdded(GameWorld* world, shared_ptr<GameObject> object) {}

	void OnObjectRemoved(GameWorld* world, shared_ptr<GameObject> object)
	{
		if (object->GetType() == GameObjectType("Asteroid")) {
			mCurrentScore += mPointsPerAsteroid;
			BroadcastScoreChanged();
		}
	}

	void AddListener(shared_ptr<IScoreListener> listener)
	{
		for (ScoreListenerList::const_iterator it = mScoreListeners.begin(); it != mScoreListeners.end(); ++it)
		{
			if ((*it).get() == listener.get()) return;
		}
		mScoreListeners.push_back(listener);
	}

	void BroadcastScoreChanged()
	{
		// Broadcast score updates to listeners.
		for (ScoreListenerList::const_iterator lit = mScoreListeners.begin(); lit != mScoreListeners.end(); ++lit) {
			if (lit->get() != NULL) (*lit)->OnScoreChanged(mCurrentScore);
		}
	}

private:
	int mCurrentScore;
	int mPointsPerAsteroid;

	typedef std::list< shared_ptr<IScoreListener> > ScoreListenerList;

	ScoreListenerList mScoreListeners;
};

#endif
