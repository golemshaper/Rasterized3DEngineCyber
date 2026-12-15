#include "GameRPGWorld.h"
#include "MonkeyMesh.h"
#include <string>

#include "TextSprites.h"
#include "TextFileReader.h";

#include "ModelFileParser.h"
#include "BMPWriter.hpp"
#include "BMPReader.hpp"
#include "ThirdPersonMovement.h"
#include "miniaudio.h"


void GameRPGWorld::Initialize()
{
	SetupStateMachine();
	
	MyScratch = new DrawScratchSpace();
	MyScratch->Initialize();
	MyScratch->Input->Tick(0.1f);
	MyScratch->seed = 16942067 + MyScratch->Input->GetMouseXYAsValue(); //Give it a new seed, or the same number sequence will aways generate. (WHICH WOULD BE GREAT FOR TESTING)
	printf("mouse GetMouseXYAsValue() value %i", MyScratch->Input->GetMouseXYAsValue()); //WARNING ITS RETURN 0 IN INIT FOR SOME REASON! DO WE NEED TO DEFER IT A FRAME?


	MyScratch->UseGouraudShading = true;
	MyScratch->UseFogHackyShading = false;
	MyScratch->UseDepthFog = true;

	SceneParser = new SceneFileParser();
	PlayerMovement = new ThirdPersonMovement();
	PlayerMovement->Pos = vec3d{ 0,-1.3f,0 };
	ModelFileParser parser;
	MyTextSprites = new TextSprites();
	Reader = new TextFileReader();
	Reader->ReadText();
	//LoadedMesh = parser.ParseFromStr(text);
	//MY PC: C:\Users\brian\source\repos\Rasterized3DEngine\SDL2GameProjectBPA\Assets
	LoadedMesh = parser.ParseModelFromFile("Assets/olexa.txt");
	LoadedMesh2 = parser.ParseModelFromFile("Assets/CubeTiledUvs.txt");

	//player
	PlayerMesh_Idle = parser.ParseModelFromFile("Assets/RPGWarriorRohan.txt");
	PlayerMesh_Walk = parser.ParseModelFromFile("Assets/RPGWarriorRohan_Walk_F1.txt");
	PlayerMesh = PlayerMesh_Idle;


	TerrrainMesh = parser.ParseModelFromFile("Assets/OverworldTerrain.txt"); 
	WaterPlaneMesh = parser.ParseModelFromFile("Assets/WaterPlaneCutoutCenter.txt");
	//LoadedMesh2 = parser.ParseFromFile("Assets/cube_model.txt");

	//How to animate:
	/*MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F0.txt"));
	MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F1.txt"));
	MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F1.txt"));
	MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F2.txt"));
	MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F3.txt"));
	MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F4.txt"));
	MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F5.txt"));
	MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F6.txt"));
	MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F0.txt"));
	MeshSequence.push_back(parser.ParseModelFromFile("Assets/Athena_F0.txt"));*/


	/*int wGB = 128, hGB = 112;
	Image01 = ReadBMP("Assets/001.bmp", wGB, hGB);*/


	int w2 = 16; int h2 = 16;
	grass = ReadBMP("Assets/grass.bmp", w2, h2);


	int w256 = 256; int h256 = 256;
	overworldTexture = ReadBMP("Assets/Overworld.bmp", w256, h256);


	int w32 = 32; int h32 = 32;
	water = ReadBMP("Assets/water.bmp", w32, w32);


	/*int w3 = 16; int h3 = 16;
	Image03 = ReadBMP("Assets/red_brick.bmp", w3, h3);
	MyScratch->SetTexture(Image03,w3,h3);*/
	
	int w64 = 64; int h64 = 64;
	Palette = ReadBMP("Assets/BasicPalette.bmp", w64, h64);

	ma_result r = ma_engine_init(NULL, &audioEngine);
	printf("engine init: %d\n", r);
	
	
	//TODO Call LoadSceneFiles()
	LoadSceneFiles();

	//init battlemode "Game". This is a game, just like this file, but we will drive it from our state machine. (By we, I mean me)
	BattleMode.Setup(MyScratch, Reader, MyTextSprites);
	BattleMode.Palette = Palette; //pass common texture file.
	//SETUP MESH IN BATTLE MODE FOR PARTY MEMBERS
	BattleMode.PlayerParty[0].Idle = PlayerMesh_Idle;
	BattleMode.PlayerParty[0].Attack = PlayerMesh_Walk;
	//Add player to the party
	BattleMode.PlayerParty[0].inParty = true;
	BattleMode.PlayerParty[0].alive = true;

	
}
void GameRPGWorld::LoadSceneFiles()
{
	LoadSceneFiles(SceneLink);
}
void GameRPGWorld::LoadSceneFiles(std::string SceneFileName)
{
	CurrentScene = SceneParser->ParseSceneFromFile(ScenePath + SceneFileName, ModelsPath,"Assets/");
	totalTime = 0.0f;

	//CLEANUP FIRST:
	DeleteAnimations();
	DeleteRandomWalkComps();
	CharacterNPCIDs.clear(); //Collect non-terrain meshes here
	MeshPropIDs.clear(); //Collect non-terrain meshes here

	//Collect tags here:
	Tag_Town = CurrentScene.GetTagID("Town");
	Tag_Hidden = CurrentScene.GetTagID("Hidden");
	Tag_Unlit = CurrentScene.GetTagID("Unlit");
	Tag_Character = CurrentScene.GetTagID("Character");
	Tag_Dialogue = CurrentScene.GetTagID("Dialogue");
	Tag_Animation = CurrentScene.GetTagID("Animation");
	Tag_SnapToGround = CurrentScene.GetTagID("SnapToGround");
	Tag_RandomWalk = CurrentScene.GetTagID("RandomWalk");
	for (int i = 0; i < CurrentScene.scene_objects.size(); i++)
	{
		//ANYTHING GOES CHAIN: You can have any or all of these:
		if (CurrentScene.scene_objects[i].HasTagByID(Tag_RandomWalk))
		{
			
			CreateRandomWalkComp(i);
		}

		//IF ELSE CHAINS: Only one of these at a time are processed! ITS AN IF-ELSE CHAIN!
		if (CurrentScene.scene_objects[i].HasTagStringCompare("Terrain"))
		{
			int MeshId = CurrentScene.scene_objects[i].model_id;
			TerrrainMesh = CurrentScene.Meshes[MeshId];
		}
		else if (CurrentScene.scene_objects[i].HasTagStringCompare("TerrainCollider"))
		{
			int MeshId = CurrentScene.scene_objects[i].model_id;
			TerrrainMeshCollider = CurrentScene.Meshes[MeshId];
		}
		else if (CurrentScene.scene_objects[i].HasTagStringCompare("PlayerSpawn"))
		{
			if (loadPositionOnce) //don't merge with the if-else above, that breaks the logic
			{
				PlayerMovement->Pos = CurrentScene.scene_objects[i].pos;
				vec3d CameraLocation = PlayerMovement->Pos;
				float CamOffsetY = 5.0f;
				vec3d CamRotation = vec3d{ MyScratch->Input->GetMovementX(), CamOffsetY, 17.5f };
				CameraSmoothRotation = CamRotation;
				CameraSmoothLocation = CameraLocation;
				loadPositionOnce = false;
			}
		}
		else if (CurrentScene.scene_objects[i].HasTagStringCompare("Character"))
		{
			CharacterNPCIDs.push_back(i); //i is the object scene ID
			CreateAnimationComp(i); //WE ARE CREATING AN ANIMATION ON CHARACTER COMPONENT, NOT ANIMATION RIGHT NOW.
									//WE COULD CHANGE THIS LATER. CHARACTER WILL ALSO DO OTHER THINGS POTENTIALLY IN FUTURE
									//CHARACTERS MAIN JOB IS NOT BEING A PROP OBJECT RIGHT NOW. ITS TIED TO THE ANIMATION CONCEPT. SO WE MUST HAVE BOTH
		}
		else if (CurrentScene.scene_objects[i].HasTagStringCompare("LightStart"))
		{
			LightStartID = i;
		}
		else if (CurrentScene.scene_objects[i].HasTagStringCompare("LightEnd"))
		{
			LightEndID = i;
		}
		else
		{
			//Replace if-else chain with a (SAFE_TO_PLACE_IN_COMMON_OBJECTS_LIST) flag!!
			//Replace if-else chain with a (SAFE_TO_PLACE_IN_COMMON_OBJECTS_LIST) flag!!
			//Replace if-else chain with a (SAFE_TO_PLACE_IN_COMMON_OBJECTS_LIST) flag!!
			//Replace if-else chain with a (SAFE_TO_PLACE_IN_COMMON_OBJECTS_LIST) flag!!
			//Replace if-else chain with a (SAFE_TO_PLACE_IN_COMMON_OBJECTS_LIST) flag!!
			//Replace if-else chain with a (SAFE_TO_PLACE_IN_COMMON_OBJECTS_LIST) flag!!
			//Replace if-else chain with a (SAFE_TO_PLACE_IN_COMMON_OBJECTS_LIST) flag!!
			//Replace if-else chain with a (SAFE_TO_PLACE_IN_COMMON_OBJECTS_LIST) flag!!
			// 
			// 
			//WARNING THIS IS THE END OF AN IF-ELSE CHAIN. THE ABOVE OBJECTS DID NOT GET PLACED IN THE "STATIC MESH PROP" DRAWING LIST!
			MeshPropIDs.push_back(i); //i is the object scene ID
		}
	}
}

void GameRPGWorld::MusicAndFadeIn(float DeltaTime)
{
	if (!MusicLimitOnce && FadeInToOverworldTimer <= 0.0f)
	{
		MusicLimitOnce = true;
		//ma_sound_init_from_file(&audioEngine, "Assets/e-thena.wav", 0, NULL, NULL, &music);
		ma_sound_init_from_file(&audioEngine, "Assets/e-thena.wav",MA_SOUND_FLAG_DECODE, NULL, NULL, &music);
		ma_sound_set_looping(&music, MA_TRUE);
		ma_sound_start(&music);
		EnableTextbox = true;
	}
	else if (MusicLimitOnce==false)
	{
		FadeInToOverworldTimer -= DeltaTime;
		float fade = (FadeInToOverworldTimer) / 1.5f;
		if (fade > 1.0f)fade = 1.0f;
		MyScratch->DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, RGB{ 0,0,0,(int)(255 * fade) });
	}
	else if(DoFadeAnotherTime)
	{
		FadeInToOverworldTimer -= DeltaTime;
		if (FadeInToOverworldTimer <= 0.0f)
		{
			DoFadeAnotherTime = false;
		}
		float fade = (FadeInToOverworldTimer) / 1.5f;
		if (fade > 1.0f)fade = 1.0f;
		MyScratch->DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, RGB{ 0,0,0,(int)(255 * fade) });
		
	}
}
void GameRPGWorld::Tick(float DeltaTime)
{
	if (sm->CurrentState == State::WorldMap)
	{
		DeltaTime = DeltaTime * 0.65f; //slower on the world map
	}
	
	/*if (DeltaTime > 0.0333f * 2.0f)
	{
		
		DeltaTime = 0.0333f * 2.0f;
		printf("LAG SPIKE\n");
	}*/
	
	//forced 30 FPS, but with slowdown of CPU or Speedup of CPU:    DeltaTime = 0.1f / 3;
	sm->Tick(DeltaTime);
	MyScratch->PrintFPS(DeltaTime, MyTextSprites);
}
void GameRPGWorld::DrawSceneObjects(float DeltaTime)
{

	DidACollision = false;
	for (int i = 0; i < MeshPropIDs.size(); ++i)
	{
		//ID
		int objId = MeshPropIDs[i];
		if (CurrentScene.scene_objects[objId].HasTagByID(Tag_Hidden))
		{
			continue; //DO NOT RENDER
		}
		//Test collisions
		CollisionProcess(objId);
		DrawSingleSceneObject(objId);
	}
	for (int i = 0; i < CharacterNPCIDs.size(); ++i)
	{
		int objId = CharacterNPCIDs[i];
		//collision check on NPCs
		CollisionProcess(objId);
	}
	if (DidACollision == false)
	{
		OnDialogueCollisonFirstEnter = true;
	}
	//Draw Characters via animation update
	ProcessAnimations(DeltaTime);
}
void GameRPGWorld::DrawSingleSceneObject(int objId)
{
	DrawSingleSceneObject(objId,vec3d{0,0,0}, {}, false);
	
}
void GameRPGWorld::DrawSingleSceneObject(int objId,vec3d CustomOffsetPos, Mesh CustomMesh, bool UseCustomMesh)
{
	

	
	//Render modifications
	
	MyScratch->MeshColor = RGB_White;
	bool UnlitState = MyScratch->DrawUnlit;
	bool FogState = MyScratch->UseDepthFog;
	bool FogHackyShadingState = MyScratch->UseFogHackyShading;
	bool GouraudState = MyScratch->UseGouraudShading;
	bool EdgeLight = false;
	bool TexturedEdgeLight = false;

	if (CurrentScene.scene_objects[objId].HasTagByID(Tag_Unlit))
	{
		MyScratch->DrawUnlit = true;
		MyScratch->UseDepthFog = false;
		MyScratch->UseGouraudShading = false;
	}
	MyScratch->print_culled_msg = false;
	if (CurrentScene.scene_objects[objId].HasTagByID(Tag_Character))
	{
		//MyScratch->print_culled_msg = true;
		// 
		// 
		// 
		// 
		//TODO: Move this to a function please
		//---------------
		//character rendering
		//---------------
		MyScratch->UseFogHackyShading = true;
		MyScratch->UseGouraudShading = false;
		EdgeLight = true;
		//---------------
		//character's shadow:
		//---------------
		MyScratch->MeshColor = RGB_Black;
		MyScratch->MeshColor.a = 128;
		MyScratch->TextureDrawOn = false;
		MyScratch->PushBackDepthBuffer(90);
		MyScratch->MoveMainspaceToExtraBuffer();
		MyScratch->DrawMesh(
			CurrentScene.Meshes[CurrentScene.scene_objects[objId].model_id],
			CurrentScene.scene_objects[objId].pos,
			vec3d{ 0,CurrentScene.scene_objects[objId].rot.y,0 },
			vec3d{ CurrentScene.scene_objects[objId].scale.x,
			0.1f,CurrentScene.scene_objects[objId].scale.z
			});
		MyScratch->BlendBuffers(0.5f);
		MyScratch->MeshColor = RGB_White;
		MyScratch->PushBackDepthBuffer(-90);

	}
	
	//TEXTURE
	int TextureID = CurrentScene.scene_objects[objId].texture_id;
	if (TextureID != -1 && CurrentScene.TexturePacks.size() >= TextureID)
	{
		MyScratch->TextureDrawOn = true;
		MyScratch->SetTexture(
			CurrentScene.TexturePacks[TextureID].TextureData,
			CurrentScene.TexturePacks[TextureID].width,
			CurrentScene.TexturePacks[TextureID].height
		);
	}

	//MESH
	if (UseCustomMesh)
	{
		MyScratch->MeshColor = CurrentScene.scene_objects[objId].color;
		MyScratch->DrawMesh(
			CustomMesh,
			CurrentScene.scene_objects[objId].pos + CustomOffsetPos,
			CurrentScene.scene_objects[objId].rot,
			CurrentScene.scene_objects[objId].scale,
			EdgeLight,
			TexturedEdgeLight);
	}
	else
	{
		MyScratch->MeshColor = CurrentScene.scene_objects[objId].color;
		MyScratch->DrawMesh(
			CurrentScene.Meshes[CurrentScene.scene_objects[objId].model_id],
			CurrentScene.scene_objects[objId].pos + CustomOffsetPos,
			CurrentScene.scene_objects[objId].rot,
			CurrentScene.scene_objects[objId].scale,
			EdgeLight,
			TexturedEdgeLight);
	}
	


	//Undo render modifications
	MyScratch->DrawUnlit = UnlitState;
	MyScratch->UseDepthFog = FogState;
	MyScratch->UseGouraudShading = GouraudState;
	MyScratch->UseFogHackyShading = FogHackyShadingState;
}
void GameRPGWorld::CollisionProcess(int objId)
{
	//Town collision
	float StandardTownSize = 12.0f;
	float LargeCastleSize = 32.0f;
	std::string TownNameDisplay;
	std::string NPCDialogue;



	if (MyScratch->SquaredDistance2D(PlayerMovement->Pos, CurrentScene.scene_objects[objId].pos) > StandardTownSize)
	{
		
		//no collision
		return;
	}
	DidACollision = true;

	if (CurrentScene.GetTagArgument(CurrentScene.scene_objects[objId], Tag_Town, TownNameDisplay))
	{
		MyScratch->DrawTextAtPos(3, 3, RGB_Yellow, TownNameDisplay.c_str(), MyTextSprites);
	}
	if (CurrentScene.GetTagArgument(CurrentScene.scene_objects[objId], Tag_Dialogue, NPCDialogue))
	{
		RequestedText = NPCDialogue.c_str();
		if (OnDialogueCollisonFirstEnter)
		{
			OnDialogueCollisonFirstEnter = false;

			textBoxProgressTick = 0.0f;
			//Allow text to re-trigger
		}
		//PrintBytes("NPCDialogue", RequestedText);
		//printf("NPC FOUND!|%s|\n", RequestedText);


	}


	
	//Other collision types:
	
}


void GameRPGWorld::PrintBytes(const char* label, const std::string& s)
{
	printf("%s (size=%zu): ", label, s.size());
	for (unsigned char c : s)
		printf("[%u]", c);
	printf("\n");
}


void GameRPGWorld::RenderMovie()
{
	float totalTime = -1.5f;
	float min = -1.5f;
	float max = 1.5f*4.0f;
	int frames = 120;
	ModelFileParser parser;
	LoadedMesh = parser.ParseModelFromFile("Assets/olexa.txt");
	for (int i = 0; i < frames; ++i)
	{
		totalTime = MyScratch->Lerp(min,max,(float)i/(float)frames);
		MyScratch->MeshColor = { 255,255,255,255 };
		MyScratch->Clear();
		MyScratch->ClearZBufffer();
		int FULL_VAL = (int)(abs(sin(totalTime)) * 255);
		int FULL_VAL2 = (int)(abs(cos(totalTime)) * 255);
		//MyScratch->DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, RGB{ FULL_VAL2 / 2,FULL_VAL,FULL_VAL,255 }, RGB{ 54,32,FULL_VAL2,255 }, RGB{ 0,0,0,255 }, RGB{ 0,0,0,255 });
		MyScratch->DrawMesh(LoadedMesh, vec3d{ 0.0f, -0.1f,-2.0f }, vec3d{ 1.5f, -totalTime ,0 }, vec3d{ 1.2,1.2,1.2 }, false);

		int screenshotIndex = i;

		std::string filename = "C:/tmp/output_" + std::to_string(screenshotIndex) + ".bmp";
		RGB ScanLineColor = { 0,0,16,255 };
		RGB ScanLineColor2 = { 18,0,0,255 };
		WriteBMP_Scaled(
			filename.c_str(),
			MyScratch->MainSpace,
			SCREEN_X,
			SCREEN_Y,
			6,
			ScanLineColor,
			ScanLineColor2
		);
	}

}



void GameRPGWorld::DrawBasics(float DeltaTime)
{
	//Basic example of drawing model to the screen
	MyScratch->ZWriteOn = false;
	
	MyScratch->Clear();
	MyScratch->ClearZBufffer();
	totalTime += DeltaTime;
	MonkeyMesh monkeymesher; //Mesh loading tool
	MyScratch->MeshColor = { 255,255,255,255 };
	MyScratch->SetCameraFOV(122);
	MyScratch->SetCamera_Legacy(vec3d{ 0.0f, -0.0f, -4.0f }, vec3d{ 0.0f,-0.1f, 1.0f });
	//use vec3d to give position, rotation, and scale
	MyScratch->DrawMesh(
		monkeymesher.GetTeapotMesh(),
		vec3d{ (sinf(totalTime * 4.0f) * 0.2f) - 1.12f,0.0f,2 },
		vec3d{ 1.0, 1.0, totalTime, },
		vec3d{ 3,3,3 }
	);
	//OPTIONAL (overlay another Teapot) (Untested)
	 //Store and clear the buffer
	MyScratch->MoveMainspaceToExtraBuffer(); MyScratch->Clear();//Clear the scren now that it's backed up 
	MyScratch->DrawMesh(
		monkeymesher.GetTeapotMesh(),
		vec3d{ (sinf(totalTime * 4.0f) * 0.2f) - 2.12f,0.0f,2 },
		vec3d{ 1.0, 1.0, totalTime, },
		vec3d{ 3,3,3 }
	);
	MyScratch->AddBuffers();

	//wave FX
	MyScratch->MeshColor = { 0,0,255,255 };
	MyScratch->DrawMesh(
		MyScratch->WaveMesh(
			monkeymesher.GetMonkeyMesh(), 12 * totalTime, 0.15f),
		vec3d{ 0.0f,0.0f,-2.25f }, vec3d{ 1.0f, 0.0f, sin(totalTime * 6.0f), },
		MyScratch->Lerp(vec3d{ 0.9f,1.2f,0.9f },
			vec3d{ 1.2f, 0.9f, 1.2f }, abs(sin(totalTime * 4.0f))),
		true
	);

	//morph FX
	MyScratch->MeshColor = { 0,222,255,255 };
	Mesh morph = MyScratch->MorphMesh(monkeymesher.GetPyrimidBoxMorph0(), monkeymesher.GetPyrimidBoxMorph(), (sin(totalTime)));
	MyScratch->DrawMesh(morph, vec3d{ 1.8f, 0.0f,-2.0f }, vec3d{ -1.0f,0,0 }, vec3d{ 0.25f,0.25f,0.25f });



	//LOAD FROM FILE STRING
}

void GameRPGWorld::AccumulatedBlur(float strength)
{
	MyScratch->BlendBuffers(BlurBuffer, 1.0f - strength); //smaller number == more blur!
	//For crazy SaGa Frontier style mix
	//MyScratch->AddBuffers(BlurBuffer); //smaller number == more blur!
	MyScratch->CopyBufferToBuffer(MyScratch->MainSpace, BlurBuffer);

}


void GameRPGWorld::TextUpdateTick(float DeltaTime)
{
	if (!EnableTextbox)
	{
		return;
	}
	textBoxProgressTick += 2.5f * DeltaTime;
	TextBoxDraw(Reader->GetStringFromSheetTag(RequestedText.c_str()));
}

void GameRPGWorld::TextBoxDraw(const char* input)
{
	if (!EnableTextbox)
	{
		return;
	}

	if (input != previous_text)
	{
		textBoxProgressTick = 0.0f;
		previous_text = input;
	}


	if (textBoxProgressTick > 5.0f)
	{
		//Auto-Advanced text until "End" tag found
		if (Reader->HasEventAtIndex(Reader->CurrentLine, "End") == false && Reader->HasEventAtIndex(Reader->CurrentLine + 1, "Start") == false)
		{
			textBoxProgressTick = 0.0f;
			TextBoxDraw(Reader->GetStringFromSheetIndex(Reader->CurrentLine + 1));
		}

		return;
	}


	//TEXT BOX
	int boarder = 2;
	//Fill
	MyScratch->DrawRectangle(
		boarder, SCREEN_Y - (64 + boarder),
		SCREEN_X - (boarder * 2),
		64,
		RGB{ 0,0,255,128 },
		RGB{ 0,222,0,128 },
			RGB{ 0,0,255,0 },
			RGB{ 0,0,111,0 }

			);

			//Top Line
			MyScratch->DrawLine(boarder, SCREEN_Y - (64 + boarder), SCREEN_X - boarder - 1, SCREEN_Y - (64 + boarder), RGB{ 222,222,222,255 });
			//Bottom Line
			MyScratch->DrawLine(boarder, SCREEN_Y - boarder, SCREEN_X - boarder - 1, SCREEN_Y - boarder, RGB{ 222,222,222,255 });
			//Right Side
			MyScratch->DrawLine(SCREEN_X - boarder - 1, SCREEN_Y - (64 + boarder), SCREEN_X - boarder - 1, SCREEN_Y - boarder, RGB{ 222,222,222,255 });
			//Left Side
			MyScratch->DrawLine(boarder, SCREEN_Y - (64 + boarder), boarder, SCREEN_Y - boarder, RGB{ 222,222,222,255 });

			//Coordinates
			const int textX = boarder + 2;
			const int textY = SCREEN_Y - (64);
			//Shadow
			MyScratch->DrawTextAtPos(textX + 1, textY + 1, { 1, 1, 1, 255, }, input, MyTextSprites, textBoxProgressTick * 0.8f);
			//Text
			MyScratch->DrawTextAtPos(textX, textY, { 255, 255, 255, 255, }, input, MyTextSprites, textBoxProgressTick * 0.8f);

			//Blinking cursor 
			if (sin(totalTime * 8.0f) > 0.0f)
			{

				MyScratch->DrawTextAtPos(SCREEN_X - 10, SCREEN_Y - boarder - 7, { 0, 255, 255, 255, }, "|", MyTextSprites, 1.0f);

			}
}


void GameRPGWorld::DeleteAnimations()
{
	for (int i = 0; i < MaxComponentCount; ++i)
	{
		AnimationComponents[i].scene_obj_id = -1;
		AnimationComponents[i].Idle = {};
		AnimationComponents[i].Walk = {};
		AnimationComponents[i].enfOfList = true; //mark as "null" data
	}
	CurrentAnimationComponentIndex = 0; //RESET!
}

void GameRPGWorld::CreateAnimationComp(int OnSceneObjectID)
{
	//Creates animation components for Scene objects marked with an Animation tag, followed by the name of the animation frame file.
	//As more animation frames get added, we'll put them in the struct. Later, some stop-motion-animations will be mixed with this morph system.
	//Morph for walking, and stop motion frames for battle. (SNES RPG style animations, or SaGa Frontier Style even)
	AnimationComponents[CurrentAnimationComponentIndex].enfOfList = false; //Mark this as a real item, and not null data.
	AnimationComponents[CurrentAnimationComponentIndex].scene_obj_id = OnSceneObjectID;
	//Defualt mesh is the idle frame
	AnimationComponents[CurrentAnimationComponentIndex].Idle = CurrentScene.Meshes[CurrentScene.scene_objects[OnSceneObjectID].model_id];
	//Get the walk frame from the tag data:
	std::string AnimFrameFileName;
	if (CurrentScene.GetTagArgument(OnSceneObjectID, Tag_Animation, AnimFrameFileName))
	{
		ModelFileParser parser;
		//if true, we now have the animation args.
		//we can only get the first animation using this method, not an entire list. To get a different arg index, provide a custom offset in the if statement above.
		AnimationComponents[CurrentAnimationComponentIndex].Walk = parser.ParseModelFromFile(ModelsPath + AnimFrameFileName + ".txt");
	}
	else
	{
		printf("Error, no animation tags on character: %s !\n", CurrentScene.scene_objects[OnSceneObjectID].AssetPath.c_str());
		AnimationComponents[CurrentAnimationComponentIndex].enfOfList = true;
	}


}

void GameRPGWorld::DeleteRandomWalkComps()
{
	for (int i = 0; i < MaxComponentCount; ++i)
	{
		RandomWalkComponents[i].scene_obj_id = -1; //-1 is like null!
	}
	CurrentWalkomponentIndex = 0; //RESET
}

void GameRPGWorld::CreateRandomWalkComp(int OnSceneObjectID)
{
	RandomWalkComponents[CurrentWalkomponentIndex].scene_obj_id = OnSceneObjectID;
	CurrentWalkomponentIndex++; //INCREMENT
}

void GameRPGWorld::ProcessWalkComps(float DeltaTime)
{
	//make all NPCs walk.
	for (int i = 0; i < MaxComponentCount; ++i)
	{
		
		if(RandomWalkComponents[i].scene_obj_id == -1)
		{
			// end of components once a -1 "null" is found.
			return;
		}

		int objId = RandomWalkComponents[i].scene_obj_id;
		vec3d safe_pos = CurrentScene.scene_objects[objId].pos;

		if (RandomWalkComponents[i].curWalkForTimer <= 0.0f)
		{

			//Starting fresh, set timer, and pick direction
			RandomWalkComponents[i].curWalkForTimer =0.2f + MyScratch->GetRandomFloat(
				RandomWalkComponents[i].walkForTimeMin,
				RandomWalkComponents[i].walkForTimeMax
			);
			//direction
			/*float dirX = (float)MyScratch->GetRandom(-1, 1);
			float dirZ = (float)MyScratch->GetRandom(-1, 1);*/

			float angle = MyScratch->GetRandomFloat(0.0f, 6.283185f);
			if (angle < 0.0f) angle = 0.0f;
			if (angle > 6.283185f) angle = 6.283185f;
			float dirX = sinf(angle);
			float dirZ = cosf(angle);
			RandomWalkComponents[i].direction.x = dirX;
			RandomWalkComponents[i].direction.z = dirZ;
			
			RandomWalkComponents[i].direction = MyScratch->Normalize(RandomWalkComponents[i].direction);
			RandomWalkComponents[i].waitTimer = MyScratch->GetRandomFloat(
				RandomWalkComponents[i].walkForTimeMin*0.5f,
				RandomWalkComponents[i].walkForTimeMax * 0.5f
			);
			
		}
		RandomWalkComponents[i].curWalkForTimer -= DeltaTime;
		if (RandomWalkComponents[i].waitTimer > 0.0f)
		{
			RandomWalkComponents[i].waitTimer -= DeltaTime;
			continue;
		}
		//--- ROTATION UPDATE
		if (RandomWalkComponents[i].followRotation)
		{
			
			float yaw = atan2f(-RandomWalkComponents[i].direction.x,-RandomWalkComponents[i].direction.z);


			CurrentScene.scene_objects[RandomWalkComponents[i].scene_obj_id].rot.y = yaw;
			//printf("Walk DIR: %f%f\n", RandomWalkComponents[i].direction.x, RandomWalkComponents[i].direction.z);
			//printf("Walk COMP ID: %i\n", i);

		}
		//--- POSTION UPDATE
		

		CurrentScene.scene_objects[RandomWalkComponents[i].scene_obj_id].pos = 
		CurrentScene.scene_objects[RandomWalkComponents[i].scene_obj_id].pos + 
		RandomWalkComponents[i].direction * RandomWalkComponents[i].speed * DeltaTime;
		
		MyScratch->LastSnapToMeshResult = false;
		if (CurrentScene.scene_objects[objId].HasTagByID(Tag_SnapToGround))
		{
			//IF WE WANT SNAP TO GROUND ON NON-WALKING OBJECTS, DO IT ON LOAD ONLY!!!!!!!
			CurrentScene.scene_objects[objId].pos = MyScratch->SnapToMesh(CurrentScene.scene_objects[objId].pos, TerrrainMeshCollider, vec3d{ 0,0,0 });
			if (MyScratch->LastSnapToMeshResult == false)
			{
				CurrentScene.scene_objects[objId].pos = safe_pos;
			}
			
			RGB NColor = CurrentScene.scene_objects[objId].color; //larger brightness then player, it's further away...
			NColor = MyScratch->Lerp(NColor, (MyScratch->SnapToMeshTriColor * 4.5f), 6.0f * DeltaTime);
			CurrentScene.scene_objects[objId].color = NColor;
		}
		if (!MyScratch->LastSnapToMeshResult)
		{
			RandomWalkComponents[i].curWalkForTimer = 0.0f;
			//pick a new direction!
		}
		
	}

}




void GameRPGWorld::ProcessAnimations(float DeltaTime)
{
	for (int i = 0; i < MaxComponentCount; ++i)
	{
		if (AnimationComponents[i].enfOfList)
		{
			//end of the line!
			return;
		}
		if (AnimationComponents[i].scene_obj_id == -1)
		{
			//bad data!
			continue;
		}
		vec3d MeshBobOffset = vec3d{ 0,abs(sin(totalTime * 12.0f)) * -0.2f,0.0f };
		
		DrawSingleSceneObject(
			AnimationComponents[i].scene_obj_id,
			MeshBobOffset,
			MyScratch->MorphMesh(AnimationComponents[i].Idle, AnimationComponents[i].Walk, sin(totalTime * 12.0f) * 0.5f),
			true
			);
			
	}
}
void GameRPGWorld::WipeFX(float DeltaTime)
{
	for (int i = TOTAL_PIXELS - 1; i > 0; --i)
	{
		if(MyScratch->GetRandom(0, 10)<4)
		{
			continue;
		}

		MyScratch->MainSpace[i] = MyScratch->MainSpace[i - 1];
	}
	// Clear the first pixel
	MyScratch->MainSpace[0] = RGB_Black;
}
void GameRPGWorld::LightningFX(int phase, float progress)
{
	if (progress <= 0.02f)
	{
		MyScratch->DrawRectangle(0, 0, SCREEN_X, (int)SCREEN_Y * 0.15f, RGB{ 255,255,0,64 }, RGB{ 255,255,255,64 }, RGB{ 255,255,255,0 }, RGB{ 255,255,0,0 });
	}
	const int total_verts = 23;
	//const int total_rand = 16;
	/*const int pseudo_random[16] =
	{
		1, -1, 4, -9, 12, -19, 17, -5,1, -5, 9, -3, 3, -1, 4, -15
	};*/

	int offset = (phase % total_verts) * 3;
	vec3d start = { SCREEN_X * 0.5f + offset, 0, 0 };
	vec3d end = { (SCREEN_X * 0.25f + offset + 2), SCREEN_Y, 0 };
	vec3d prev = start;
	vec3d camera_offset = { CameraSmoothRotation.y,0,0 };
	float additional_progress_time = 0.0f;

	int mult = 2; //make color brighter
	RGB StartColor = { 255 * mult,0,255 * mult,(int)(255 * (1 - progress)) };
	RGB EndColor = { 255 * mult,255 * mult,0,0 };


	for (int i = 0; i < total_verts; i++)
	{
		float t0 = (float)(i + 1) / (float)total_verts;

		// Step toward the end point
		vec3d halfway = MyScratch->Lerp(start, end, t0);

		// Apply horizontal offset
		//halfway.x += pseudo_random[(int)(i + phase) % total_rand];
		halfway.x += MyScratch->GetNext(-8, 8);

		// Draw segment
		MyScratch->DrawLine(prev.x, prev.y, halfway.x, halfway.y, MyScratch->Lerp(StartColor, EndColor, t0 * 2.0f));

		prev = halfway;
	}
}

//STATE MACHINE
void GameRPGWorld::SetupStateMachine()
{
	sm = new StateMachine();
	sm->MapState(State::WorldMap, [this]() { StateOverworldUpdate(); });
	sm->MapState(State::BattleTransition, [this]() { StateBattleTransitionUpdate(); }, [this]() { StateBattleTransitionStart(); });
	sm->MapState(State::Battle, [this]() { StateBattleUpdate(); }, [this]() { StateBattleStart(); });

	//INIT
	sm->SetState(State::WorldMap);
}


//UPDATE STATES
void GameRPGWorld::StateOverworldUpdate()
{
	
	float DeltaTime = sm->StateDeltaTime;
	MyScratch->MaxLambertDarkness = 0.25f;
	MyScratch->UseFrustumCulling = false; //don't cull large mesh
	MyScratch->UsePillowShadeNormals = false;
	//Instead of ticking directly, we will have a state machine for the game modes. The scene file itself will tell the engine what mode the scene should be in.
	//A battle scene file, will change to the battle mode state, and when the battle scene load, the game will be in battle mode!

	//TODO Implement Gouraud shading.

	if (MyScratch->Input->GetToggleDepthKey())
	{
		MyScratch->Input->ResetToggleDepthKey();
		LoadSceneFiles();
		return;
	}
	//Music
	//DeltaTime = 1.0f / 30.0f; //classic slowdown
	//---------------
	//Setup:
	//---------------
	totalTime += DeltaTime;
	animTimer += DeltaTime;
	//MyScratch->LightDir = { sin(totalTime),cos(totalTime),sin(totalTime) };

	MyScratch->ZWriteOn = false;
	MyScratch->CopyBufferToBuffer(MyScratch->MainSpace, CopyOfPreviousFrame);
	MyScratch->Clear();
	MyScratch->ClearZBufffer();
	MyScratch->TextureDrawOn = false;
	int w16 = 16; int h16 = 16;
	int w32 = 32; int h32 = 32;
	int wGB = 128; int hGB = 112;
	int w256 = 256; int h256 = 256;
	int w64 = 64; int h64 = 64;
	vec3d PlayerScale = vec3d{ 2.5f,2.5f,2.5f };


	MyScratch->MeshColor = RGB_White;


	//---------------
	//PLAYER MOVEMENT:
	//---------------
	PlayerMovement->UpdateMovement(DeltaTime, MyScratch);
	if (PlayerMovement->IsMoving())
	{
		//printf("%f", StepsUntilEncounter);

		//REMOVE ME!
		//REMOVE ME!
		//REMOVE ME!
		//REMOVE ME!
		//REMOVE ME!
		//StepsUntilEncounter = 0.0f;
		//REMOVE ME!
		//REMOVE ME!
		//REMOVE ME!
		//REMOVE ME!
		//REMOVE ME!
		//REMOVE ME!

		StepsUntilEncounter -= DeltaTime;
		if (StepsUntilEncounter <= 0.0f)
		{
			//BATTLE!
			if (StepsUntilEncounter <= 0.0f);
			sm->SetState(State::BattleTransition);
			return;
		}
		
	}
	PlayerMovement->ApplyGroundSnap(TerrrainMeshCollider, MyScratch, vec3d{ 0,-1.3f,0 });
	//animate
	vec3d PlayerOffset = vec3d{ 0,abs(sin(totalTime * 12.0f)) * -0.2f,0.0f };
	if (PlayerMovement->IsMoving())
	{
		PlayerMesh = MyScratch->MorphMesh(PlayerMesh_Idle, PlayerMesh_Walk, sin(totalTime * 12.0f) * 0.5f);
	}
	else
	{
		PlayerMesh = PlayerMesh_Idle;
		PlayerOffset = vec3d{ 0,0,0 };
	}

	vec3d PlayerLocation = PlayerMovement->Pos; //CIRCLE: vec3d{ sin(totalTime) * 10.0f,-12.5f,cos(totalTime) * 8.0f };
	//---------------
	//CAMERA:
	//---------------
	if (MyScratch->Input->mouseY < 175.0f)
	{
		//mobile camera controls
		MyScratch->Input->mode_mouse_controls_camera = true;
	}
	else
	{
		MyScratch->Input->mode_mouse_controls_camera = false;
	}
	//printf("MOUSE Y:%f\n", MyScratch->Input->mouseY);
	//Camera code should move in to the ThridPersonMovement function once I get a chance!
	PlayerMovement->CameraOrientation.x += PlayerMovement->CameraRotationSpeed * DeltaTime * MyScratch->Input->GetCameraXAxis();
	float orbitAngle = PlayerMovement->CameraOrientation.x;
	float c = cos(orbitAngle);
	float s = sin(orbitAngle);
	vec3d baseOffset = { 0.0f, -5.9f, -17.5f };
	vec3d offset;
	offset.x = baseOffset.x * c + baseOffset.z * s;
	offset.y = baseOffset.y;
	offset.z = -baseOffset.x * s + baseOffset.z * c;
	//INTERESTING HILL ONLY VIEW CAMERA:    vec3d CameraLocation = vec3d{ PlayerLocation.x,-3.0f,PlayerLocation.z } + offset;
	vec3d CameraLocation = vec3d{ PlayerLocation.x,3.0f,PlayerLocation.z } + offset; //use PlayerLocation+offset to get the old behavior


	float CamOffsetY = 5.0f;
	vec3d CamRotation = vec3d{ MyScratch->Input->GetMovementX(), CamOffsetY, 17.5f };

	CamRotation = PlayerLocation - CameraLocation + vec3d{ MyScratch->Input->GetMovementX(),0,0 };


	CameraSmoothRotation = MyScratch->Lerp(CameraSmoothRotation, CamRotation, (PlayerMovement->Speed / 2.0f) * DeltaTime);
	CameraSmoothLocation = MyScratch->Lerp(CameraSmoothLocation, CameraLocation, (PlayerMovement->Speed / 2.0f) * DeltaTime);
	MyScratch->SetCamera_Legacy(CameraSmoothLocation, CameraSmoothRotation);
	//MyScratch->SetCameraFOV(90);
	MyScratch->SetCameraFOV(65);

	//Push zbuffer back to make more "room" for the depth of the scene
	MyScratch->ClearZBufffer();



	//---------------
	// Lighting
	// --------------
	MyScratch->LightDir = MyScratch->Normalize(CurrentScene.scene_objects[LightStartID].pos - CurrentScene.scene_objects[LightEndID].pos);

	//---------------
	//collision + offset
	//---------------
	PlayerLocation = MyScratch->SnapToMesh(PlayerLocation, TerrrainMeshCollider, vec3d{ 0,0,0 });
	vec3d PlayerLocationMirrored = { PlayerLocation.x,-PlayerLocation.y + 27.0f, PlayerLocation.z }; //was 29.0f

	//---------------
	//LIGHTNING
	//---------------
	/*LightningFX(lightning_phase, lightning);
	LightningFX(lightning_phase + 3, lightning * 1.5f);
	lightning += DeltaTime;
	if (lightning >= 9.5f)
	{
		lightning = 0.0f;
		lightning_phase++;
	}*/
	//---------------
	//water:
	//---------------
	
	MyScratch->ZWriteOn = false; //Depth  off so we can draw as far as possible!
	vec3d WaterLocation = { PlayerLocation.x,0.0f,PlayerLocation.z };
	MyScratch->SetTexture(water, w32, h32);
	MyScratch->TextureDrawOn = true;
	//Scroll the uvs, and add the water plane location to make water look infinite
	MyScratch->UvOffsetGlobal = vec2d{ (totalTime * 0.25f) + (WaterLocation.x * 0.05f),(totalTime * 0.25f) - (WaterLocation.z * 0.05f) }; //Scrolling UV effect. Use this for water later!
	//Wave mesh:
	Mesh wave = MyScratch->WaveMesh(WaterPlaneMesh, totalTime * 12.0f, 0.25f);
	MyScratch->UseFrustumCulling = false;
	MyScratch->DrawMesh(wave, WaterLocation, vec3d{ 0,0,0 }, vec3d{ 1.0f,1.0f,1.0f });
	


	//Water second layerFX overlay:
	MyScratch->MoveMainspaceToExtraBuffer();

	MyScratch->UseFrustumCulling = false;
	MyScratch->UvOffsetGlobal = vec2d{ (totalTime * -0.25f) + (WaterLocation.x * 0.05f),(totalTime * -0.25f) - (WaterLocation.z * 0.05f) }; //Scrolling UV effect. Use this for water later!
//MyScratch->DrawMesh(wave, WaterLocation, vec3d{ 0,0,0 }, vec3d{ 1.0f,1.0f,1.0f });




	//Reflection:
	MyScratch->DrawMesh(PlayerMesh, PlayerLocationMirrored, vec3d{ 0,PlayerMovement->GetYaw(),0 }, vec3d{ PlayerScale.x,-PlayerScale.y,PlayerScale.z });
	MyScratch->BlendBuffers(0.25f + abs(sin(totalTime)) * 0.5f); //blend two water layers
	MyScratch->ClearZBufffer();//don't need this

	

	//TODO: Try drawing the water at half resolution by rendering it to a temporary buffer somehow.

	//---------------
	//terrain:
	//---------------


	MyScratch->PushBackDepthBuffer(20000); //Give us pleanty of space to draw the terrain!
	//MyScratch->PushBackDepthBuffer(675); //mobile draw dist
	MyScratch->ZWriteOn = true;
	MyScratch->UvOffsetGlobal = vec2d{ 0.0f,0.0f };
	MyScratch->SetTexture(overworldTexture, w256, h256);
	MyScratch->TextureDrawOn = true;
	//MyScratch->DrawMesh(TerrrainMesh, vec3d{ 0,0,0 }, vec3d{ 0,0,0 }, vec3d{ 1.0f,1.0f,1.0f });
	MyScratch->DrawMesh(TerrrainMesh, vec3d{ 0,0,0 }, vec3d{ 0,0,0 }, vec3d{ 1.0f,1.0f,1.0f });



	

	MyScratch->UseFrustumCulling = true;//Now cull like normal


	//AccumulatedBlur(0.75f); //Blur only BKG if called here!
	//---------------
	//player's shadow:
	//---------------
	MyScratch->MeshColor = RGB_Black;
	MyScratch->MeshColor.a = 128;
	MyScratch->TextureDrawOn = false;
	MyScratch->PushBackDepthBuffer(90);
	MyScratch->MoveMainspaceToExtraBuffer();
	MyScratch->DrawMesh(PlayerMesh, PlayerLocation + vec3d{ 0,0,0 }, vec3d{ 0,PlayerMovement->GetYaw(),0 }, vec3d{ PlayerScale.x,0.1f,PlayerScale.z });
	MyScratch->BlendBuffers(0.5f);
	//---------------
	//player:
	//---------------

	MyScratch->UseDepthFog = false;
	MyScratch->UseFogHackyShading = true;
	MyScratch->UseGouraudShading = false;
	MyScratch->SetTexture(Palette, w64, h64);
	GI_Lighting = MyScratch->Lerp(GI_Lighting, (MyScratch->SnapToMeshTriColor) * 2.5f, 6.0f * DeltaTime);//psudo lighting
	MyScratch->MeshColor = GI_Lighting; //psudo lighting
	MyScratch->TextureDrawOn = true;


	//edge light
	MyScratch->MeshColor = GI_Lighting * 2.0f;
	MyScratch->DrawMesh(PlayerMesh, PlayerLocation + PlayerOffset - vec3d{ 0.09f,0.09f,0.0f }, vec3d{ 0,PlayerMovement->GetYaw(),0 }, PlayerScale);
	MyScratch->PushBackDepthBuffer(32);
	//end edge light
	MyScratch->MeshColor = GI_Lighting; //psudo lighting
	//normal render
	MyScratch->DrawMesh(PlayerMesh, PlayerLocation + PlayerOffset, vec3d{ 0,PlayerMovement->GetYaw(),0 }, PlayerScale);

	//if (true) { return; /*DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME DELETE ME */ }




	MyScratch->UseDepthFog = true;
	MyScratch->UseFogHackyShading = false;
	MyScratch->UseGouraudShading = true;


	//TEXT MAPPED TO PLAYER:
	//vec3d player_2d_loc = MyScratch->Get2DPointFromLastLocation();
	//MyScratch->DrawTextDropShadow(player_2d_loc.x, player_2d_loc.y, RGB_White, "Hello", MyTextSprites, 1.0f);

	//----------------
	//NPC WALK:
	//----------------
	ProcessWalkComps(DeltaTime);

	////---------------
	////Scene file objects:
	////---------------
	DrawSceneObjects(DeltaTime);
	//---------------
	//FX:
	//---------------
	MyScratch->MoveMainspaceToExtraBuffer();
	MyScratch->BrightnessContrastOnBuffer(MyScratch->MainSpace, 0.7f, 2.5f);
	MusicAndFadeIn(DeltaTime);

	//---------------
	//Text
	//---------------
	TextUpdateTick(DeltaTime);

}

void GameRPGWorld::StateBattleTransitionStart()
{
	//reset encoutner rate!
	StepsUntilEncounter = MyScratch->GetRandomFloat(8.0f, 17.0f);
	MyScratch->CopyBufferToBuffer(CopyOfPreviousFrame, MyScratch->MainSpace);
	MyScratch->CopyBufferToBuffer(CopyOfPreviousFrame, MyScratch->ExtraBuffer);
	MyScratch->ZWriteOn = false;
	ma_engine_play_sound(&audioEngine, "Assets/noise_transition.wav", NULL);

}

void GameRPGWorld::StateBattleTransitionUpdate()
{
	WipeFX(sm->StateDeltaTime);
	MyScratch->MoveMainspaceToExtraBuffer();
	MyScratch->Clear(RGB_Black);//wipe to black
	MyScratch->BlendBuffers(1.5f * sm->StateDeltaTime); //blend black with previous frame!

	//MyScratch->DrawTextAtPos(3, 3, RGB_Blue, "ENCOUNTER STARTED", MyTextSprites);
	
	if (sm->TimeInState >= 1.5f)
	{
		sm->SetState(State::Battle);
	}

}

void GameRPGWorld::StateBattleStart()
{
	BattleMode.battleFinished = false;
	//TODO: Load enemies here
	BattleMode.StartBattle();

}

void GameRPGWorld::StateBattleUpdate()
{
	BattleMode.Tick(sm->StateDeltaTime);
	if (BattleMode.battleFinished)
	{
		FadeInToOverworldTimer = 1.0f;
		DoFadeAnotherTime = true;
		sm->SetState(State::WorldMap);
	}
}

GameRPGWorld::~GameRPGWorld()
{
	delete Reader;
	Reader = nullptr;
	delete sm;
	sm = nullptr;
	delete MyScratch;
	MyScratch = nullptr;
	delete MyTextSprites;
	MyTextSprites = nullptr;
	delete grass;
	grass = nullptr;
	delete PlayerMovement;
	PlayerMovement = nullptr;
}



