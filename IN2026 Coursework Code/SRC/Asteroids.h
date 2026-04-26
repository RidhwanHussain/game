#ifndef __ASTEROIDS_H__
#define __ASTEROIDS_H__

#include "GameUtil.h"
#include "GameSession.h"
#include "IKeyboardListener.h"
#include "IGameWorldListener.h"
#include "IScoreListener.h" 
#include "ScoreKeeper.h"
#include "IPlayerListener.h"
#include <vector>

class GameObject;
class Spaceship;
class GUILabel;

// Lives + listeners live here so Asteroids does not depend on a separate Player.h
class AsteroidsLifePilot : public IGameWorldListener
{
public:
	AsteroidsLifePilot() { mLifeCount = 3; }
	virtual ~AsteroidsLifePilot() {}

	void Reset() { mLifeCount = 3; }
	void AddLife(int extra_lives = 1) { mLifeCount += extra_lives; }
	int GetLives() const { return mLifeCount; }

	void OnWorldUpdated(GameWorld* world) {}

	void OnObjectAdded(GameWorld* world, shared_ptr<GameObject> object) {}

	void OnObjectRemoved(GameWorld* world, shared_ptr<GameObject> object)
	{
		if (object->GetType() == GameObjectType("Spaceship")) {
			mLifeCount -= 1;
			BroadcastPlayerKilled();
		}
	}

	void AddListener(shared_ptr<IPlayerListener> listener)
	{
		for (PilotListenerList::const_iterator it = mPilotListeners.begin(); it != mPilotListeners.end(); ++it)
		{
			if ((*it).get() == listener.get()) return;
		}
		mPilotListeners.push_back(listener);
	}

	void BroadcastPlayerKilled()
	{
		for (PilotListenerList::const_iterator lit = mPilotListeners.begin();
			lit != mPilotListeners.end(); ++lit) {
			if (lit->get() != NULL) (*lit)->OnPlayerKilled(mLifeCount);
		}
	}

private:
	int mLifeCount;

	typedef std::list< shared_ptr<IPlayerListener> > PilotListenerList;
	PilotListenerList mPilotListeners;
};

class Asteroids : public GameSession, public IKeyboardListener, public IGameWorldListener, public IScoreListener, public IPlayerListener
{
public:
	Asteroids(int argc, char* argv[]);
	virtual ~Asteroids(void);

	virtual void Start(void);
	virtual void Stop(void);

	// Keyboard signals, painted in key-strokes /////////////////////////////////

	void OnKeyPressed(uchar key, int x, int y);
	void OnKeyReleased(uchar key, int x, int y);
	void OnSpecialKeyPressed(int key, int x, int y);
	void OnSpecialKeyReleased(int key, int x, int y);

	// Score echoes from shattered stones ///////////////////////////////////////

	void OnScoreChanged(int score);

	// Player fate notices //////////////////////////////////////////////////////

	void OnPlayerKilled(int lives_left);

	// World event whispers /////////////////////////////////////////////////////

	void OnWorldUpdated(GameWorld* world) {}
	void OnObjectAdded(GameWorld* world, shared_ptr<GameObject> object) {}
	void OnObjectRemoved(GameWorld* world, shared_ptr<GameObject> object);

	// Timed cues across the starfield /////////////////////////////////////////
	void OnTimer(int value);

private:
	enum SessionState
	{
		STATE_MENU,
		STATE_INSTRUCTIONS,
		STATE_HIGHSCORES,
		STATE_PLAYING,
		STATE_ENTER_TAG
	};

	struct SkyScoreEntry
	{
		string tag;
		int score;
	};

	shared_ptr<Spaceship> mStarship;
	shared_ptr<GUILabel> mScoreGlyph;
	shared_ptr<GUILabel> mLivesGlyph;
	shared_ptr<GUILabel> mGameOverGlyph;
	shared_ptr<GUILabel> mOverlayTitleGlyph;
	shared_ptr<GUILabel> mOverlayHintGlyph;
	shared_ptr<GUILabel> mPowerGlyph;
	vector< shared_ptr<GUILabel> > mOverlayGlyphLines;

	uint mCurrentLevel;
	uint mRemainingAsteroids;
	SessionState mSessionState;
	int mMenuCursor;
	bool mBonusesAwake;
	int mNextLifeBonusScore;
	int mNextShieldBonusScore;
	int mNextVolleyBonusScore;
	bool mShieldActive;
	bool mVolleyActive;
	int mPendingFinalScore;
	string mPendingPilotTag;
	vector<SkyScoreEntry> mSkyScores;

	shared_ptr<GameObject> CreateSpaceship();
	void ComposeSkyInterface();
	void SetCockpitHudVisible(bool visible);
	void SetConstellationOverlayVisible(bool visible);
	void PaintMainMenuText();
	void PaintInstructionsScreen();
	void PaintHighScoreScreen();
	void PaintTagEntryScreen();
	void ReturnToMenuSky();
	void LaunchNightSortie();
	void ClearDriftingObjects();
	void LoadConstellationLedger();
	void SaveConstellationLedger();
	void RecordConstellationScore(const string& tag, int score);
	void RefreshLivesGlyphFromPilot();
	void SetStarShield(bool enabled);
	void SetCometVolley(bool enabled);
	void RefreshPowerGlyph();
	void ScatterAsteroids(const uint asteroid_total);
	shared_ptr<GameObject> ForgeExplosionBurst();

	const static uint CUE_SHOW_GAME_OVER = 0;
	const static uint CUE_START_NEXT_LEVEL = 1;
	const static uint CUE_CREATE_NEW_PLAYER = 2;
	const static uint CUE_EXPIRE_SHIELD = 3;
	const static uint CUE_EXPIRE_VOLLEY = 4;

	ScoreKeeper mScoreKeeper;
	AsteroidsLifePilot mPlayer;
};

#endif