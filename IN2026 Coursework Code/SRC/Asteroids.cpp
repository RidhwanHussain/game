#include "Asteroid.h"
#include "Asteroids.h"
#include "Animation.h"
#include "AnimationManager.h"
#include "GameUtil.h"
#include "GameWindow.h"
#include "GameWorld.h"
#include "GameDisplay.h"
#include "Spaceship.h"
#include "BoundingShape.h"
#include "BoundingSphere.h"
#include "GUILabel.h"
#include "Explosion.h"
#include <algorithm>
#include <cctype>

// PUBLIC INSTANCE CONSTRUCTORS ///////////////////////////////////////////////

/** Constructor. The night sky is set before the first brush stroke. */
Asteroids::Asteroids(int argc, char* argv[])
	: GameSession(argc, argv)
{
	mCurrentLevel = 0;
	mRemainingAsteroids = 0;
	mSessionState = STATE_MENU;
	mMenuCursor = 0;
	mBonusesAwake = true;
	mNextLifeBonusScore = 200;
	mNextShieldBonusScore = 150;
	mNextVolleyBonusScore = 250;
	mShieldActive = false;
	mVolleyActive = false;
	mPendingFinalScore = 0;
}

/** Destructor. */
Asteroids::~Asteroids(void)
{
}

// PUBLIC INSTANCE METHODS ////////////////////////////////////////////////////

/** Start the voyage beneath a swirling sky. */
void Asteroids::Start()
{
	// Keep a shared handle to this session object.
	shared_ptr<Asteroids> thisPtr = shared_ptr<Asteroids>(this);

	// Listen for world changes.
	mGameWorld->AddListener(thisPtr.get());

	// Listen for keyboard input.
	mGameWindow->AddKeyboardListener(thisPtr);

	// Track score events from world object removals.
	mGameWorld->AddListener(&mScoreKeeper);

	// Reflect score updates in the HUD.
	mScoreKeeper.AddListener(thisPtr);

	// Soft light so the sprites remain visible.
	GLfloat ambient_light[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	GLfloat diffuse_light[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glLightfv(GL_LIGHT0, GL_AMBIENT, ambient_light);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse_light);
	glEnable(GL_LIGHT0);

	Animation* explosion_anim = AnimationManager::GetInstance().CreateAnimationFromFile("explosion", 64, 1024, 64, 64, "explosion_fs.png");
	Animation* asteroid1_anim = AnimationManager::GetInstance().CreateAnimationFromFile("asteroid1", 128, 8192, 128, 128, "asteroid1_fs.png");
	Animation* spaceship_anim = AnimationManager::GetInstance().CreateAnimationFromFile("spaceship", 128, 128, 128, 128, "spaceship_fs.png");

	// Build the user interface labels.
	ComposeSkyInterface();
	LoadConstellationLedger();
	ReturnToMenuSky();

	// Track player lives as objects are removed.
	mGameWorld->AddListener(&mPlayer);

	// React to life-loss events.
	mPlayer.AddListener(thisPtr);

	// Hand over to the engine loop.
	GameSession::Start();
}

/** Stop the current game. */
void Asteroids::Stop()
{
	// Stop the game
	GameSession::Stop();
}

// PUBLIC INSTANCE METHODS IMPLEMENTING IKeyboardListener /////////////////////

void Asteroids::OnKeyPressed(uchar key, int x, int y)
{
	switch (mSessionState)
	{
	case STATE_PLAYING:
		if (key == ' ' && mStarship.get() != NULL) mStarship->Shoot();
		return;

	case STATE_MENU:
		if (key != 13) return;
		switch (mMenuCursor)
		{
		case 0: LaunchNightSortie(); break;
		case 1:
			mBonusesAwake = !mBonusesAwake;
			PaintMainMenuText();
			break;
		case 2: PaintInstructionsScreen(); break;
		case 3: PaintHighScoreScreen(); break;
		default: break;
		}
		return;

	case STATE_INSTRUCTIONS:
	case STATE_HIGHSCORES:
		if (key == 'b' || key == 'B' || key == 27) ReturnToMenuSky();
		return;

	case STATE_ENTER_TAG:
		if (key == 8)
		{
			if (!mPendingPilotTag.empty()) mPendingPilotTag.erase(mPendingPilotTag.length() - 1);
			PaintTagEntryScreen();
			return;
		}
		if (key == 13)
		{
			RecordConstellationScore(mPendingPilotTag.empty() ? "PLAYER" : mPendingPilotTag, mPendingFinalScore);
			mPendingPilotTag.clear();
			PaintHighScoreScreen();
			return;
		}
		if (std::isalnum((unsigned char)key) && mPendingPilotTag.length() < 12)
		{
			mPendingPilotTag.push_back((char)key);
			PaintTagEntryScreen();
		}
		return;
	}
}

void Asteroids::OnKeyReleased(uchar key, int x, int y) {}

void Asteroids::OnSpecialKeyPressed(int key, int x, int y)
{
	if (mSessionState == STATE_MENU)
	{
		const int menu_count = 4;
		int delta = 0;
		if (key == GLUT_KEY_UP) delta = -1;
		if (key == GLUT_KEY_DOWN) delta = 1;
		if (delta != 0)
		{
			mMenuCursor = (mMenuCursor + delta + menu_count) % menu_count;
			PaintMainMenuText();
		}
		return;
	}

	if (mSessionState != STATE_PLAYING) return;

	switch (key)
	{
		// Up arrow begins forward thrust.
	case GLUT_KEY_UP: mStarship->Thrust(10); break;
		// Left arrow spins anti-clockwise.
	case GLUT_KEY_LEFT: mStarship->Rotate(90); break;
		// Right arrow spins clockwise.
	case GLUT_KEY_RIGHT: mStarship->Rotate(-90); break;
		// Any other key is ignored.
	default: break;
	}
}

void Asteroids::OnSpecialKeyReleased(int key, int x, int y)
{
	if (mSessionState != STATE_PLAYING) return;

	switch (key)
	{
		// Releasing up arrow ends thrust.
	case GLUT_KEY_UP: mStarship->Thrust(0); break;
		// Releasing left arrow ends rotation.
	case GLUT_KEY_LEFT: mStarship->Rotate(0); break;
		// Releasing right arrow ends rotation.
	case GLUT_KEY_RIGHT: mStarship->Rotate(0); break;
		// Any other key is ignored.
	default: break;
	}
}


// PUBLIC INSTANCE METHODS IMPLEMENTING IGameWorldListener ////////////////////

void Asteroids::OnObjectRemoved(GameWorld* world, shared_ptr<GameObject> object)
{
	if (mSessionState != STATE_PLAYING) return;

	if (object->GetType() == GameObjectType("Asteroid"))
	{
		shared_ptr<GameObject> explosion = ForgeExplosionBurst();
		explosion->SetPosition(object->GetPosition());
		explosion->SetRotation(object->GetRotation());
		mGameWorld->AddObject(explosion);
		mRemainingAsteroids--;
		if (mRemainingAsteroids <= 0)
		{
			SetTimer(500, CUE_START_NEXT_LEVEL);
		}
	}
}

// PUBLIC INSTANCE METHODS IMPLEMENTING ITimerListener ////////////////////////

void Asteroids::OnTimer(int value)
{
	if (mSessionState != STATE_PLAYING && value != CUE_SHOW_GAME_OVER) return;
	switch (value)
	{
	case CUE_CREATE_NEW_PLAYER:
		mStarship->Reset();
		mGameWorld->AddObject(mStarship);
		break;
	case CUE_START_NEXT_LEVEL:
		++mCurrentLevel;
		ScatterAsteroids(10 + (2 * mCurrentLevel));
		break;
	case CUE_EXPIRE_SHIELD:
		SetStarShield(false);
		break;
	case CUE_EXPIRE_VOLLEY:
		SetCometVolley(false);
		break;
	case CUE_SHOW_GAME_OVER:
		SetStarShield(false);
		SetCometVolley(false);
		ClearDriftingObjects();
		SetCockpitHudVisible(false);
		SetConstellationOverlayVisible(true);
		PaintTagEntryScreen();
		break;
	default:
		break;
	}

}

// PROTECTED INSTANCE METHODS /////////////////////////////////////////////////
shared_ptr<GameObject> Asteroids::CreateSpaceship()
{
	// Build and configure the player ship object.
	mStarship = make_shared<Spaceship>();
	mStarship->SetBoundingShape(make_shared<BoundingSphere>(mStarship->GetThisPtr(), 4.0f));
	shared_ptr<Shape> bullet_shape = make_shared<Shape>("bullet.shape");
	mStarship->SetBulletShape(bullet_shape);
	Animation* anim_ptr = AnimationManager::GetInstance().GetAnimationByName("spaceship");
	shared_ptr<Sprite> spaceship_sprite =
		make_shared<Sprite>(anim_ptr->GetWidth(), anim_ptr->GetHeight(), anim_ptr);
	mStarship->SetSprite(spaceship_sprite);
	mStarship->SetScale(0.1f);
	mStarship->SetInvulnerable(mShieldActive);
	mStarship->SetWeaponUpgradeEnabled(mVolleyActive);
	// Reset the ship to world centre.
	mStarship->Reset();
	// Return ship so caller can add it to the world.
	return mStarship;

}

void Asteroids::SetCockpitHudVisible(bool visible)
{
	mScoreGlyph->SetVisible(visible);
	mLivesGlyph->SetVisible(visible);
	mPowerGlyph->SetVisible(visible);
	if (!visible) mGameOverGlyph->SetVisible(false);
}

void Asteroids::SetConstellationOverlayVisible(bool visible)
{
	mOverlayTitleGlyph->SetVisible(visible);
	mOverlayHintGlyph->SetVisible(visible);
	for (size_t i = 0; i < mOverlayGlyphLines.size(); ++i)
	{
		mOverlayGlyphLines[i]->SetVisible(visible);
	}
}

void Asteroids::PaintMainMenuText()
{
	mSessionState = STATE_MENU;
	mOverlayTitleGlyph->SetText("STARRY ASTEROIDS");
	mOverlayHintGlyph->SetText("UP/DOWN: CHOOSE  ENTER: BEGIN");

	string difficulty = mBonusesAwake ? "ON" : "OFF";
	string options[4];
	options[0] = "BEGIN THE NIGHT FLIGHT";
	options[1] = "BONUS STROKES: " + difficulty;
	options[2] = "HOW TO STEER THE CANVAS";
	options[3] = "HALL OF STAR SCORES";

	for (int i = 0; i < 4; ++i)
	{
		const string prefix = (i == mMenuCursor) ? "> " : "  ";
		mOverlayGlyphLines[i]->SetText(prefix + options[i]);
	}

	mOverlayGlyphLines[4]->SetText("BONUSES: EXTRA LIFE, BRIEF SHIELD, BRIEF MULTI-SHOT");
	mOverlayGlyphLines[5]->SetText("BONUSES ALSO ADD +5 SCORE PER ASTEROID");
	for (size_t i = 6; i < mOverlayGlyphLines.size(); ++i) mOverlayGlyphLines[i]->SetText("");
}

void Asteroids::PaintInstructionsScreen()
{
	mSessionState = STATE_INSTRUCTIONS;
	mOverlayTitleGlyph->SetText("GUIDE TO THE NIGHT SKY");
	mOverlayHintGlyph->SetText("PRESS B OR ESC TO RETURN");
	mOverlayGlyphLines[0]->SetText("ARROW KEYS: GUIDE THE SHIP");
	mOverlayGlyphLines[1]->SetText("SPACE: CAST BULLETS");
	mOverlayGlyphLines[2]->SetText("BREAK ASTEROIDS TO GAIN SCORE");
	mOverlayGlyphLines[3]->SetText("DO NOT COLLIDE WITH ASTEROIDS");
	mOverlayGlyphLines[4]->SetText(mBonusesAwake ? "BONUSES AWAKE" : "BONUSES ASLEEP");
	mOverlayGlyphLines[5]->SetText("- EXTRA LIVES");
	mOverlayGlyphLines[6]->SetText("- TEMP INVULNERABILITY");
	mOverlayGlyphLines[7]->SetText("- TEMP MULTI-SHOT WEAPON");
	for (int i = 8; i < (int)mOverlayGlyphLines.size(); ++i) mOverlayGlyphLines[i]->SetText("");
}

void Asteroids::PaintHighScoreScreen()
{
	mSessionState = STATE_HIGHSCORES;
	mOverlayTitleGlyph->SetText("HALL OF STAR SCORES");
	mOverlayHintGlyph->SetText("PRESS B OR ESC TO RETURN");
	for (size_t i = 0; i < mOverlayGlyphLines.size(); ++i) mOverlayGlyphLines[i]->SetText("");

	if (mSkyScores.empty())
	{
		mOverlayGlyphLines[0]->SetText("NO CONSTELLATIONS YET");
		return;
	}

	size_t show_count = (mSkyScores.size() < 5) ? mSkyScores.size() : 5;
	for (size_t i = 0; i < show_count; ++i)
	{
		std::ostringstream line;
		line << (i + 1) << ". " << mSkyScores[i].tag << " - " << mSkyScores[i].score;
		mOverlayGlyphLines[i]->SetText(line.str());
	}
}

void Asteroids::PaintTagEntryScreen()
{
	mSessionState = STATE_ENTER_TAG;
	mOverlayTitleGlyph->SetText("THE SKY FALLS SILENT");
	mOverlayHintGlyph->SetText("ENTER TAG THEN PRESS ENTER");
	for (size_t i = 0; i < mOverlayGlyphLines.size(); ++i) mOverlayGlyphLines[i]->SetText("");

	std::ostringstream score_line;
	score_line << "FINAL SCORE: " << mPendingFinalScore;
	mOverlayGlyphLines[0]->SetText(score_line.str());
	mOverlayGlyphLines[1]->SetText("TAG: " + mPendingPilotTag + "_");
	mOverlayGlyphLines[2]->SetText("(A-Z, 0-9, BACKSPACE)");
}

void Asteroids::ReturnToMenuSky()
{
	ClearDriftingObjects();
	ScatterAsteroids(8);
	SetCockpitHudVisible(false);
	SetConstellationOverlayVisible(true);
	mMenuCursor = 0;
	PaintMainMenuText();
}

void Asteroids::LaunchNightSortie()
{
	ClearDriftingObjects();
	mPlayer.Reset();
	mScoreKeeper.SetPointsPerAsteroid(mBonusesAwake ? 15 : 10);
	mScoreKeeper.Reset();
	if (mBonusesAwake) mPlayer.AddLife(1);
	mNextLifeBonusScore = 200;
	mNextShieldBonusScore = 150;
	mNextVolleyBonusScore = 250;
	SetStarShield(false);
	SetCometVolley(false);
	mCurrentLevel = 0;
	mGameOverGlyph->SetVisible(false);

	SetConstellationOverlayVisible(false);
	SetCockpitHudVisible(true);
	RefreshLivesGlyphFromPilot();

	mSessionState = STATE_PLAYING;
	mGameWorld->AddObject(CreateSpaceship());
	if (mBonusesAwake)
	{
		SetStarShield(true);
		SetTimer(3000, CUE_EXPIRE_SHIELD);
	}
	ScatterAsteroids(10);
}

void Asteroids::ClearDriftingObjects()
{
	mGameWorld->ClearObjects();
	mRemainingAsteroids = 0;
}

void Asteroids::LoadConstellationLedger()
{
	mSkyScores.clear();
	ifstream in_file("highscores.txt");
	if (!in_file.is_open()) return;

	string tag;
	int score = 0;
	while (in_file >> tag >> score)
	{
		SkyScoreEntry entry;
		entry.tag = tag;
		entry.score = score;
		mSkyScores.push_back(entry);
	}
	in_file.close();

	std::stable_sort(mSkyScores.begin(), mSkyScores.end(),
		[](const SkyScoreEntry& a, const SkyScoreEntry& b) { return a.score > b.score; });
	if (mSkyScores.size() > 10) mSkyScores.erase(mSkyScores.begin() + 10, mSkyScores.end());
}

void Asteroids::SaveConstellationLedger()
{
	ofstream out_file("highscores.txt", ios::trunc);
	for (size_t i = 0; i < mSkyScores.size(); ++i)
	{
		out_file << mSkyScores[i].tag << " " << mSkyScores[i].score << std::endl;
	}
}

void Asteroids::RecordConstellationScore(const string& tag, int score)
{
	SkyScoreEntry entry;
	entry.tag = tag;
	entry.score = score;
	vector<SkyScoreEntry>::iterator insert_at = mSkyScores.begin();
	while (insert_at != mSkyScores.end() && insert_at->score >= entry.score) ++insert_at;
	mSkyScores.insert(insert_at, entry);
	if (mSkyScores.size() > 10) mSkyScores.pop_back();
	SaveConstellationLedger();
}

void Asteroids::RefreshLivesGlyphFromPilot()
{
	std::ostringstream msg_stream;
	msg_stream << "Lives: " << mPlayer.GetLives();
	mLivesGlyph->SetText(msg_stream.str());
}

void Asteroids::SetStarShield(bool enabled)
{
	mShieldActive = enabled && mBonusesAwake;
	if (mStarship.get() != NULL) mStarship->SetInvulnerable(mShieldActive);
	RefreshPowerGlyph();
}

void Asteroids::SetCometVolley(bool enabled)
{
	mVolleyActive = enabled && mBonusesAwake;
	if (mStarship.get() != NULL) mStarship->SetWeaponUpgradeEnabled(mVolleyActive);
	RefreshPowerGlyph();
}

void Asteroids::RefreshPowerGlyph()
{
	if (!mBonusesAwake)
	{
		mPowerGlyph->SetText("Power-ups: OFF");
		return;
	}

	string inv = mShieldActive ? "INVULN ON" : "INVULN OFF";
	string weapon = mVolleyActive ? "MULTI-SHOT ON" : "MULTI-SHOT OFF";
	mPowerGlyph->SetText("Power-ups: " + inv + " | " + weapon);
}

void Asteroids::ScatterAsteroids(const uint asteroid_total)
{
	mRemainingAsteroids = asteroid_total;
	for (uint i = 0; i < asteroid_total; i++)
	{
		Animation* anim_ptr = AnimationManager::GetInstance().GetAnimationByName("asteroid1");
		shared_ptr<Sprite> asteroid_sprite
			= make_shared<Sprite>(anim_ptr->GetWidth(), anim_ptr->GetHeight(), anim_ptr);
		asteroid_sprite->SetLoopAnimation(true);
		shared_ptr<GameObject> asteroid = make_shared<Asteroid>();
		asteroid->SetBoundingShape(make_shared<BoundingSphere>(asteroid->GetThisPtr(), 10.0f));
		asteroid->SetSprite(asteroid_sprite);
		asteroid->SetScale(0.2f);
		mGameWorld->AddObject(asteroid);
	}
}

void Asteroids::ComposeSkyInterface()
{
	// Add a subtle border around the game display.
	mGameDisplay->GetContainer()->SetBorder(GLVector2i(10, 10));
	// Create score label.
	mScoreGlyph = make_shared<GUILabel>("Score: 0");
	// Anchor score at top-left.
	mScoreGlyph->SetVerticalAlignment(GUIComponent::GUI_VALIGN_TOP);
	// Attach score label to container.
	shared_ptr<GUIComponent> score_component
		= static_pointer_cast<GUIComponent>(mScoreGlyph);
	mGameDisplay->GetContainer()->AddComponent(score_component, GLVector2f(0.0f, 1.0f));

	// Create lives label.
	mLivesGlyph = make_shared<GUILabel>("Lives: 3");
	// Anchor lives at bottom-left.
	mLivesGlyph->SetVerticalAlignment(GUIComponent::GUI_VALIGN_BOTTOM);
	// Attach lives label to container.
	shared_ptr<GUIComponent> lives_component = static_pointer_cast<GUIComponent>(mLivesGlyph);
	mGameDisplay->GetContainer()->AddComponent(lives_component, GLVector2f(0.0f, 0.0f));

	// Create center message label.
	mGameOverGlyph = shared_ptr<GUILabel>(new GUILabel("THE SKY FALLS SILENT"));
	// Keep the label centered and hidden by default.
	mGameOverGlyph->SetHorizontalAlignment(GUIComponent::GUI_HALIGN_CENTER);
	mGameOverGlyph->SetVerticalAlignment(GUIComponent::GUI_VALIGN_MIDDLE);
	mGameOverGlyph->SetVisible(false);
	// Attach center label to container.
	shared_ptr<GUIComponent> game_over_component
		= static_pointer_cast<GUIComponent>(mGameOverGlyph);
	mGameDisplay->GetContainer()->AddComponent(game_over_component, GLVector2f(0.5f, 0.5f));

	mOverlayTitleGlyph = make_shared<GUILabel>("");
	mOverlayTitleGlyph->SetHorizontalAlignment(GUIComponent::GUI_HALIGN_CENTER);
	mOverlayTitleGlyph->SetVerticalAlignment(GUIComponent::GUI_VALIGN_MIDDLE);
	shared_ptr<GUIComponent> overlay_title_component = static_pointer_cast<GUIComponent>(mOverlayTitleGlyph);
	mGameDisplay->GetContainer()->AddComponent(overlay_title_component, GLVector2f(0.5f, 0.85f));

	mOverlayHintGlyph = make_shared<GUILabel>("");
	mOverlayHintGlyph->SetHorizontalAlignment(GUIComponent::GUI_HALIGN_CENTER);
	mOverlayHintGlyph->SetVerticalAlignment(GUIComponent::GUI_VALIGN_MIDDLE);
	shared_ptr<GUIComponent> overlay_hint_component = static_pointer_cast<GUIComponent>(mOverlayHintGlyph);
	mGameDisplay->GetContainer()->AddComponent(overlay_hint_component, GLVector2f(0.5f, 0.12f));

	for (int i = 0; i < 10; ++i)
	{
		shared_ptr<GUILabel> line = make_shared<GUILabel>("");
		line->SetHorizontalAlignment(GUIComponent::GUI_HALIGN_CENTER);
		line->SetVerticalAlignment(GUIComponent::GUI_VALIGN_MIDDLE);
		shared_ptr<GUIComponent> line_component = static_pointer_cast<GUIComponent>(line);
		float y = 0.72f - (0.08f * i);
		mGameDisplay->GetContainer()->AddComponent(line_component, GLVector2f(0.5f, y));
		mOverlayGlyphLines.push_back(line);
	}

	mPowerGlyph = make_shared<GUILabel>("Power-ups: OFF");
	mPowerGlyph->SetVerticalAlignment(GUIComponent::GUI_VALIGN_TOP);
	mPowerGlyph->SetHorizontalAlignment(GUIComponent::GUI_HALIGN_RIGHT);
	shared_ptr<GUIComponent> powerup_component = static_pointer_cast<GUIComponent>(mPowerGlyph);
	mGameDisplay->GetContainer()->AddComponent(powerup_component, GLVector2f(1.0f, 1.0f));
	RefreshPowerGlyph();

	SetConstellationOverlayVisible(false);
	SetCockpitHudVisible(false);
}

void Asteroids::OnScoreChanged(int score)
{
	if (mSessionState != STATE_PLAYING) return;

	// Compose score text.
	std::ostringstream msg_stream;
	msg_stream << "Score: " << score;
	// Push score text to HUD.
	std::string score_msg = msg_stream.str();
	mScoreGlyph->SetText(score_msg);

	while (mBonusesAwake && score >= mNextLifeBonusScore)
	{
		mPlayer.AddLife(1);
		RefreshLivesGlyphFromPilot();
		mNextLifeBonusScore += 200;
	}

	while (mBonusesAwake && score >= mNextShieldBonusScore)
	{
		SetStarShield(true);
		SetTimer(5000, CUE_EXPIRE_SHIELD);
		mNextShieldBonusScore += 300;
	}

	while (mBonusesAwake && score >= mNextVolleyBonusScore)
	{
		SetCometVolley(true);
		SetTimer(8000, CUE_EXPIRE_VOLLEY);
		mNextVolleyBonusScore += 400;
	}
}

void Asteroids::OnPlayerKilled(int lives_left)
{
	if (mSessionState != STATE_PLAYING) return;

	shared_ptr<GameObject> explosion = ForgeExplosionBurst();
	explosion->SetPosition(mStarship->GetPosition());
	explosion->SetRotation(mStarship->GetRotation());
	mGameWorld->AddObject(explosion);

	// Compose lives text.
	std::ostringstream msg_stream;
	msg_stream << "Lives: " << lives_left;
	// Push lives text to HUD.
	std::string lives_msg = msg_stream.str();
	mLivesGlyph->SetText(lives_msg);

	if (lives_left > 0)
	{
		if (mBonusesAwake)
		{
			SetStarShield(true);
			SetTimer(3000, CUE_EXPIRE_SHIELD);
		}
		SetTimer(1000, CUE_CREATE_NEW_PLAYER);
	}
	else
	{
		mPendingFinalScore = mScoreKeeper.GetScore();
		SetTimer(10, CUE_SHOW_GAME_OVER);
	}
}

shared_ptr<GameObject> Asteroids::ForgeExplosionBurst()
{
	Animation* anim_ptr = AnimationManager::GetInstance().GetAnimationByName("explosion");
	shared_ptr<Sprite> explosion_sprite =
		make_shared<Sprite>(anim_ptr->GetWidth(), anim_ptr->GetHeight(), anim_ptr);
	explosion_sprite->SetLoopAnimation(false);
	shared_ptr<GameObject> explosion = make_shared<Explosion>();
	explosion->SetSprite(explosion_sprite);
	explosion->Reset();
	return explosion;
}




