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
    uint32_t fg_color; //rgba8888
    uint32_t bg_color; //rgba8888
    uint32_t scale_factor;
} config_t;

typedef enum {
    QUIT,
    RUNNING,
    PAUSED,
} emulator_state_t;

typedef struct {
    emulator_state_t state;
    uint8_t ram[4096];
    bool display[64*32];
    uint16_t stack[12];  //subroutine stack
    uint8_t V[16];  //data registers v0 - vf
    uint16_t I;  //index register
    uint16_t PC; //program counter
    uint8_t delay_timer;
    uint8_t sound_timer;
    bool keypad[16];
    const char *rom_name;
}chip8_t;

bool init_sdl(sdl_t *sdl,const config_t config){
    if(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)){
        SDL_Log("Could not initialize sdl %s\n",SDL_GetError());
        return false;
    }

    sdl->window = SDL_CreateWindow("chip8",config.window_width * config.scale_factor,config.window_height * config.scale_factor,0);

    if(!sdl->window){
        SDL_Log("Could not create window %s\n",SDL_GetError());
        return false;
    }

    sdl->renderer = SDL_CreateRenderer(sdl->window, NULL);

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
        .window_height = 32,
        .fg_color = 0xFFFFFFFF,
        .bg_color = 0xFFFF00FF,
        .scale_factor = 20
    };

    for(int i = 1;i < argc;i++){
        (void)argv[i];
    }

    return true;
}

bool init_chip8(chip8_t *chip8,const char rom_name[]){
    const uint32_t entry_point = 0x200;

    const uint8_t font[] = {
        0xF0, 0x90, 0x90, 0x90, 0xF0,   // 0   
        0x20, 0x60, 0x20, 0x20, 0x70,   // 1  
        0xF0, 0x10, 0xF0, 0x80, 0xF0,   // 2 
        0xF0, 0x10, 0xF0, 0x10, 0xF0,   // 3
        0x90, 0x90, 0xF0, 0x10, 0x10,   // 4    
        0xF0, 0x80, 0xF0, 0x10, 0xF0,   // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0,   // 6
        0xF0, 0x10, 0x20, 0x40, 0x40,   // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0,   // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0,   // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90,   // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0,   // B
        0xF0, 0x80, 0x80, 0x80, 0xF0,   // C
        0xE0, 0x90, 0x90, 0x90, 0xE0,   // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0,   // E
        0xF0, 0x80, 0xF0, 0x80, 0x80,   // F
    };

    memcpy(chip8->ram[0],font,sizeof(font));

    FILE *rom = fopen(rom_name,"rb");
    if(!rom){
        SDL_Log("Rom file %s is inalid or does not exist \n",rom_name);
        return false;
    }

    fseek(rom,0,SEEK_END);
    const size_t rom_size = ftell(rom);
    const size_t max_size = sizeof chip8->ram - entry_point;
    rewind(rom);

    if(rom_size > max_size){
        SDL_Log("Rom file %s is too large rom size: %zu max size: %zu \n",rom_name, rom_size, max_size);
        return false;
    }
    
    if(fread(&chip8->ram[entry_point], rom_size, 1, rom) != 1){
        SDL_Log("Could not read Rom file %s into memory: \n",rom_name);
        return false;
    };
    fclose(rom);

    chip8->state = RUNNING;
    chip8->PC = entry_point;
    chip8->rom_name = rom_name;
    return true;
}

void final_cleanup(const sdl_t sdl){
    SDL_DestroyRenderer(sdl.renderer);
    SDL_DestroyWindow(sdl.window);
    SDL_Quit();
}

void clear_screen(const sdl_t sdl,const config_t config){
    const uint8_t r = (config.bg_color >> 24) & 0xFF;
    const uint8_t g = (config.bg_color >> 16) & 0xFF;
    const uint8_t b = (config.bg_color >> 8) & 0xFF;
    const uint8_t a = (config.bg_color >> 0) & 0xFF;

    SDL_SetRenderDrawColor(sdl.renderer,r,g,b,a);
    SDL_RenderClear(sdl.renderer);
}

void update_screen(const sdl_t sdl){
    SDL_RenderPresent(sdl.renderer);
}

void handle_input(chip8_t *chip8){
    SDL_Event event;
    while(SDL_PollEvent(&event)){
        switch (event.type){
            case SDL_EVENT_QUIT:
                chip8->state = QUIT;
                return;
            case SDL_EVENT_KEY_DOWN:
                switch(event.key.key){
                    case SDLK_ESCAPE:
                        chip8->state = QUIT;
                        return;
                    default:
                        break;
                }
                break;
            case SDL_EVENT_KEY_UP:
                // printf("key event\n");
                break;
            default:
                break;
        }
    }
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

    // clear_screen(sdl,config);

    //initial clear
    // SDL_RenderClear(sdl.renderer);
    chip8_t chip8 = {0};
    const char *rom_name = argv[1];
    if(!init_chip8(&chip8,rom_name)) exit(EXIT_FAILURE);

    while(chip8.state != QUIT){
        handle_input(&chip8);

        if(chip8.state == PAUSED) continue;

        SDL_Delay(16);

        clear_screen(sdl,config);
        update_screen(sdl);
    }

    //cleanup
    final_cleanup(sdl);

    puts("testing");
    exit(EXIT_SUCCESS);
}