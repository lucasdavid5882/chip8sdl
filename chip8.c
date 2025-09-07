#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include <SDL3/SDL.h>

typedef struct {
    SDL_Window * window;
    SDL_Renderer * renderer;
} sdl_t;

typedef struct {
    uint32_t window_width;
    uint32_t window_height;
} config_t;

bool init_sdl(sdl_t *sdl,const config_t config){
    if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0){
        SDL_Log("Could not initialize sdl %s\n",SDL_GetError());
        return false;
    }

    sdl->window = SDL_CreateWindow("chip8",config.window_width,config.window_height,0);

    if(!sdl->window){
        SDL_Log("Could not create window %s\n",SDL_GetError());
        return false;
    }

    sdl->window = SDL_CreateRenderer(sdl->window, NULL);

    if(!sdl->renderer){
        SDL_Log("Could not create renderer %s\n",SDL_GetError());
        return false;
    }

    return true;
}

bool set_config_from_args(config_t *config,int argc,char **argv){
    // (void)argc;
    // (void)argv;

    // config->window_width = 640;
    // config->window_height = 320;

    *config = (config_t){
        .window_width = 64,
        .window_height = 32
    };

    for(int i = 1;i < argc;i++){
        (void)argv[i];
    }

    return true;
}

void final_cleanup(const sdl_t sdl){
    SDL_DestroyRenderer(sdl.renderer);
    SDL_DestroyWindow(sdl.window);
    SDL_Quit();
}

int main(int argc,char ** argv){
    (void)argc;
    (void)argv;


    //config
    config_t config = {0};
    if(!set_config_from_args(&config,argc,argv))exit(EXIT_FAILURE);
    //initialize sdl
    sdl_t sdl = {0};
    if(!init_sdl(&sdl,config)){
        exit(EXIT_FAILURE);
    }

    //initial clear
    SDL_RenderClear(sdl.renderer);

    while(true){
        
    }

    //cleanup
    final_cleanup(sdl);

    puts("testing");
    exit(EXIT_SUCCESS);
}