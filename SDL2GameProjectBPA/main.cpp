#include <SDL3/SDL.h>
#include <iostream>


//Audio----------------------------
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
//---------------------------------


#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

#include "DrawScratchSpace.h"
#include "Game.h"
#include "GameOne.h"
#include "GameRPGWorld.h"
#include "GameAthenaSlashEmUp.h"
#include "GameModelViewer.h"
#include "HelloSceneFile.h"
#include "GameAthenaRailShmup.h"


//
//Game* TheGame = new Game();
//GameOne* TheGame = new GameOne(); //<-Camera Animation demo
//GameModelViewer* TheGame = new GameModelViewer();
//HelloSceneFile* TheGame = new HelloSceneFile();
//GameAthenaSlashEmUp* TheGame = new GameAthenaSlashEmUp();
GameRPGWorld* TheGame = new GameRPGWorld();
//GameAthenaRailShmup* TheGame = new GameAthenaRailShmup();

//For another game example, inherit the base class, and override the Tick function. GameTwo* TheGame = new GameTwo();
//You can also make different tick function with different states for different game modes/screens/scenes in the Game class!

Uint64 lastTicks = SDL_GetTicks();  // Store this at the end of your previous frame


const int PIXEL_SCALE = 6;
//CHANGE HERE TO MATCH SCRATCH SIZE
const int SCREEN_NATIVE_X = SCREEN_X;
const int SCREEN_NATIVE_Y = SCREEN_Y;// 160;

//const int SCREEN_NATIVE_X = 135; //youtube shorts aspect
//const int SCREEN_NATIVE_Y = 240;// 160;

const int SCREEN_WIDTH = SCREEN_NATIVE_X * PIXEL_SCALE;
const int SCREEN_HEIGHT = SCREEN_NATIVE_Y * PIXEL_SCALE;


//void DrawCircle(SDL_Renderer* renderer, int centerX, int centerY, int radius) {
//    const int sides = 64; // More sides = smoother circle
//    for (int i = 0; i < sides; ++i) {
//        float theta1 = 2.0f * SDL_PI_F * i / sides;
//        float theta2 = 2.0f * SDL_PI_F * (i + 1) / sides;
//
//        int x1 = centerX + static_cast<int>(radius * SDL_cosf(theta1));
//        int y1 = centerY + static_cast<int>(radius * SDL_sinf(theta1));
//        int x2 = centerX + static_cast<int>(radius * SDL_cosf(theta2));
//        int y2 = centerY + static_cast<int>(radius * SDL_sinf(theta2));
//
//        SDL_RenderLine(renderer, x1, y1, x2, y2);
//    }
//}

bool run(SDL_Renderer* renderer) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            return false;
        } else if (event.type == SDL_EVENT_KEY_DOWN) {
            if (event.key.key == SDLK_ESCAPE) {
                return false;
            }
        }
    }



    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Black background

    //GAME UPDATE
    
    // At the start of your current frame
    Uint64 currentTicks = SDL_GetTicks();
    float deltaTime = (currentTicks - lastTicks) / 1000.0f;  // Convert to seconds
    lastTicks = currentTicks;
    

    TheGame->Tick(deltaTime);

    //SCAN LINE DATA
    bool ScanLineOn = false;
    int ColorChangeTwo = 0;
    RGB ScanLineColor = { 0,0,16 };
    RGB ScanLineColor2 = {18,0,0 };
    float TrueScanlineHeight = 0.75f;
    //DRAW
    for (int y = 0; y < SCREEN_NATIVE_Y; y+=1)  //do y+=2 for scan lines
    {
        ScanLineOn = !ScanLineOn;
        ColorChangeTwo++;
        for (int x = 0; x < SCREEN_NATIVE_X; ++x) {
            ScanLineOn = !ScanLineOn;


            int index = y * SCREEN_NATIVE_X + x;
            RGB color = TheGame->MyScratch->MainSpace[index];
            if (ScanLineOn)
            {
                RGB LocalColor = ScanLineColor;
                if (ColorChangeTwo>=2)
                {
                    LocalColor = ScanLineColor2;
                    ColorChangeTwo = 0;
                }

                //apply dither:
                color = color + LocalColor ;
                
            }
            //Fix clip
            if (color.r > 255)color.r = 255;
            if (color.g > 255)color.g = 255;
            if (color.b > 255)color.b = 255;
            if (color.r < 0)color.r = 0;
            if (color.g < 0)color.g = 0;
            if (color.b < 0)color.b = 0;

            SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);

            // SDL_RenderPoint(renderer, x, y); // SDL3 renamed this from SDL_RenderDrawPoint

            SDL_FRect pixelRect = {
                static_cast<float>(x * PIXEL_SCALE),
                static_cast<float>(y * PIXEL_SCALE),
                static_cast<float>(PIXEL_SCALE),
                static_cast<float>(PIXEL_SCALE* TrueScanlineHeight)
            };

            SDL_RenderFillRect(renderer, &pixelRect); 
        }
    }


    // update the screen
    SDL_RenderPresent(renderer);
   // SDL_Delay(16); // ~30 FPS cap
    //SDL_Delay(4); // ~60 FPS cap
    SDL_Delay(2); // 


    return true;
}

// The entry point for the browser. Called every frame
bool wasm_main(double time, void* renderer) {
    return run((SDL_Renderer *) renderer);
}

int main(int argc, char* argv[]) {
    
    //INIT GAME
    TheGame->Initialize();   //We may need to add resolution parameters here...
    SDL_PumpEvents();//used to be in the input code. Trying it here to see if it helps audio stutter

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    SDL_Window* window = SDL_CreateWindow("CyberAthena", SCREEN_WIDTH, SCREEN_HEIGHT, 0);  //Instead of 0, use SDL_WINDOW_RESIZABLE  
    if (!window) {
        std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer Error: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

#ifdef __EMSCRIPTEN__
  std::cout << "Registering request_animation_frame(wasm_main)" << std::endl;
  // Register the `wasm_main` as the entry point for the browser
  emscripten_request_animation_frame_loop(wasm_main, renderer);
#else
    // Standard dekstop logic
    SDL_Event event;
    while (true) {
        if (!run(renderer)) {
            break;
        }
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
#endif

    return 0;
}
