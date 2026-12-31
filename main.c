//For the most part is in accordance with classic chip8 behaviour, as well as Octo Chip8 behaviour. have not implemented clipping when sprites hit the edge of the screen

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include "SDL3/SDL.h"
#include "SDL3/SDL_main.h"

//Chip-8 struct. parts of the emulated machine
typedef struct chip8
{
    uint16_t opcode;
    uint8_t memory[4096];
    uint8_t display[64 * 32];
    uint16_t PC; //Program counter
    uint16_t I; //Index register
    uint8_t v[16]; //General purpose variable registers
    uint8_t delayTimer;
    uint8_t soundTimer;
    uint16_t stack[16];
    uint8_t sp; //Stack pointer
    uint8_t keyboard[16];
    bool draw_flag;

} chip8;

//Chip-8 emulating functions: load ROM into memory -> fetch, decode, execute cycle
uint8_t loadRom(char *file, chip8 *chip);
uint16_t fetch(chip8 *chip);
void execute(SDL_Texture *tex, chip8* chip, SDL_Renderer *ren);
void draw(SDL_Texture *tex, chip8 *chip, SDL_Renderer *ren);
void _60hz(chip8 *chip, SDL_Texture *tex, SDL_Renderer *ren);

//Set global variables for SDL handling
SDL_Window *window;
SDL_Renderer *render;
SDL_Texture *screen;
SDL_Event event;
bool running = true;

uint64_t last_counter;
double timer_accumulator = 0.0;

double cpu_accumulator = 0.0;
uint64_t cpu_counter;

int main(int argc, char *argv[])
{
    //Initialize the machine by memset-ing the display, registers, and memory with 0s. Set its program counter and stack pointer to 0
    chip8 machine;
    memset(machine.display, 0, 2048);
    memset(machine.v, 0, 16);
    memset(machine.memory, 0, 4096);
    memset(machine.keyboard, 0, 16);
    machine.draw_flag = false;
    machine.PC = 0x200;
    machine.sp = 0;
    machine.delayTimer = 0;
    machine.soundTimer = 0;

    last_counter = SDL_GetPerformanceCounter();
    cpu_counter = last_counter;

    //Seed rand()
    srand(time(NULL));

    //Initialize fontset and store it in memory at 0x000
    uint8_t fontset[80] =
    {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };
    memcpy(machine.memory, fontset, sizeof(fontset));

    //Loads ROM into chip-8's "memory"
    if(loadRom(argv[1], &machine) == 0)
    {
        printf("\nCould not open file or file was empty\n");
    }
    //printf("%x\n", machine.memory[machine.PC] << 8 | machine.memory[machine.PC + 1]);

    //SDL init
    SDL_Init(SDL_INIT_VIDEO);
    window = SDL_CreateWindow("Chip 8", 640, 320, 0);
    render = SDL_CreateRenderer(window, NULL);
    SDL_SetRenderVSync(render, 1);
    SDL_SetRenderLogicalPresentation(render, 64, 32, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
    SDL_SetRenderDrawColor(render, 0, 0, 0, 255);
    SDL_RenderClear(render);

    screen = SDL_CreateTexture(render, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, 64, 32);
    SDL_SetTextureScaleMode(screen, SDL_SCALEMODE_NEAREST);

    //Main Loop
    while (running) 
    {
        while (SDL_PollEvent(&event)) {
            switch(event.type)
            {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                
                case SDL_EVENT_KEY_DOWN:

                    switch (event.key.key)
                    {
                        case SDLK_X: machine.keyboard[0x0] = 1; break;
                        case SDLK_1: machine.keyboard[0x1] = 1; break;
                        case SDLK_2: machine.keyboard[0x2] = 1; break;
                        case SDLK_3: machine.keyboard[0x3] = 1; break;
                        case SDLK_4: machine.keyboard[0xC] = 1; break;
                        case SDLK_Q: machine.keyboard[0x4] = 1; break;
                        case SDLK_W: machine.keyboard[0x5] = 1; break;
                        case SDLK_E: machine.keyboard[0x6] = 1; break;
                        case SDLK_R: machine.keyboard[0xD] = 1; break;
                        case SDLK_A: machine.keyboard[0x7] = 1; break;
                        case SDLK_S: machine.keyboard[0x8] = 1; break;
                        case SDLK_D: machine.keyboard[0x9] = 1; break;
                        case SDLK_F: machine.keyboard[0xE] = 1; break;
                        case SDLK_Z: machine.keyboard[0xA] = 1; break;
                        case SDLK_C: machine.keyboard[0xB] = 1; break;
                        case SDLK_V: machine.keyboard[0xF] = 1; break;

                        default:
                            break;
                    }
                    break;

                case SDL_EVENT_KEY_UP:

                    switch (event.key.key)
                    {
                        case SDLK_X: machine.keyboard[0x0] = 0; break;
                        case SDLK_1: machine.keyboard[0x1] = 0; break;
                        case SDLK_2: machine.keyboard[0x2] = 0; break;
                        case SDLK_3: machine.keyboard[0x3] = 0; break;
                        case SDLK_4: machine.keyboard[0xC] = 0; break;
                        case SDLK_Q: machine.keyboard[0x4] = 0; break;
                        case SDLK_W: machine.keyboard[0x5] = 0; break;
                        case SDLK_E: machine.keyboard[0x6] = 0; break;
                        case SDLK_R: machine.keyboard[0xD] = 0; break;
                        case SDLK_A: machine.keyboard[0x7] = 0; break;
                        case SDLK_S: machine.keyboard[0x8] = 0; break;
                        case SDLK_D: machine.keyboard[0x9] = 0; break;
                        case SDLK_F: machine.keyboard[0xE] = 0; break;
                        case SDLK_Z: machine.keyboard[0xA] = 0; break;
                        case SDLK_C: machine.keyboard[0xB] = 0; break;
                        case SDLK_V: machine.keyboard[0xF] = 0; break;

                        default:
                            break;
                    }
                    break;

                default:
                    break;
            }
        }

        //execution timing. decoupled from timer decrementing and screen refreshing, which is coupled and done in the _60hz function.
        uint64_t now = SDL_GetPerformanceCounter();
        uint64_t freq = SDL_GetPerformanceFrequency();

        //change to > 1.0 / 1500.0 to get rid of sprite flickering. will turn off disp.wait quirk in the check-quirks rom as it wants 2 ms / instruction or 1 s / 500 instruction
        const double cpu_interval = 1.0 / 1500.0;

        double delta = (double)(now - cpu_counter) / (double)freq;
        cpu_counter = now;

        cpu_accumulator += delta;

        while (cpu_accumulator >= cpu_interval)
        {
            execute(screen, &machine, render);
            cpu_accumulator -= cpu_interval;
        }

        //decrease 60 timers per second and present screen 60 times per second
        _60hz(&machine, screen, render);
    }

    //SDL deinit
    SDL_DestroyTexture(screen);
    SDL_DestroyRenderer(render);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}

uint16_t fetch(chip8 *chip)
{
    uint16_t code = 0;
    code = chip->memory[chip->PC] << 8 | chip->memory[chip->PC + 1]; //Shifts value stored at memory[PC] 8 bits to the left, from 0xFF to 0xFF00 and OR's it with memory[PC + 1] 0xEE to get 0xFFEE
    chip->PC += 2; //Increments PC by 2 to get to the next instruction

    return code;
}

void execute(SDL_Texture *tex, chip8 *chip, SDL_Renderer *ren)
{
    chip->opcode = fetch(chip);

    uint8_t x = (chip->opcode & 0x0F00) >> 8; //Register x
    uint8_t y = (chip->opcode & 0x00F0) >> 4; //Register y
    uint8_t n = chip->opcode & 0x000F; //Number from 0x0 - 0xF
    uint8_t nn = chip->opcode & 0x00FF; //Number from 0x00 - 0xFF
    uint16_t nnn = chip->opcode & 0x0FFF; //12 bit address
    uint8_t keypressed;

    switch (chip->opcode & 0xF000)
    {
    case 0x0000:
        switch (chip->opcode & 0x0FFF)
        {
        case 0x00E0: //Clear Screen
            memset(chip->display, 0, 64 * 32);
            draw(tex, chip, ren);
            break;

        case 0x00EE: //Return from subroutine
            (chip->sp)--;
            chip->PC = chip->stack[chip->sp];
            break;
        
        default:
            break;
        }
        break; 

    case 0x1000: //Jump
        chip->PC = nnn;
        break;

    case 0x2000: //Call subroutine: pops current PC to stack and sets PC to nnn
        chip->stack[chip->sp] = chip->PC;
        chip->PC = nnn;
        (chip->sp)++;
        break;

    case 0x3000: //Skip next instruction if register x is equal to nn
        if(chip->v[x] == nn)
        {
            chip->PC += 2;
        }
        break;

    case 0x4000: //Skip next instruction if register x is not equal to nn
        if(chip->v[x] != nn)
        {
            chip->PC += 2;
        }
        break;

    case 0x5000: //Skip next instruction if register x is equal to register y
        if(chip->v[x] == chip->v[y])
        {
            chip->PC += 2;
        }
        break;
        
    case 0x6000: //Set register
        chip->v[x] = nn;
        break;

    case 0x7000: //Add to register
        chip->v[x] += nn;
        break;

    case 0x8000:
        switch(n) // 0x8000 instructions are need further decoding. The least significant digit, n, is used for each different instruction
        {
        case 0x0000: //0x8XY0 set register x to register y
            chip->v[x] = chip->v[y];
            break;
        
        case 0x0001: //0x8XY1 set register x to logical or of register x and y
            chip->v[x] |= chip->v[y];
            chip->v[0xF] = 0;
            break;

        case 0x0002: //0x8XY2 set register x to logical and of register x and y
            chip->v[x] &= chip->v[y];
            chip->v[0xF] = 0;
            break;

        case 0x0003: //0x8XY3 set register x to logical xor of register x and y
            chip->v[x] ^= chip->v[y];
            chip->v[0xF] = 0;
            break;

        case 0x0004: {//0x8XY4 add with carry. v[x] = v[x] + v[y]
            uint32_t i = chip->v[x] + chip->v[y];
            uint8_t carry;
            if(i > 255)
            {
                carry = 0x01;
            }
            else if(i <= 255)
            {
                carry = 0x00;
            }
            chip->v[x] = i & 0x00FF;
            chip->v[0xF] = carry;
        }
            break;
        
        case 0x0005: {//0x8XY5 subtract with carry. v[x] = v[x] - v[y]
            uint8_t carry;
            if(chip->v[x] >= chip->v[y]) carry = 1;
            else carry = 0;
            chip->v[x] -= chip->v[y];
            chip->v[0xF] = carry;
        }
            break;

        case 0x0006: {//0x8XY6 set v[0xF] to v[x] LSB. v[x] is shifted right by 0x01
            uint8_t lsb = chip->v[y] & 0x01;
            chip->v[x] = chip->v[y] >> 0x01;
            chip->v[0xF] = lsb;
        }
            break;
        
        case 0x0007: {//0x8XY7 subract with carry. v[x] = v[y] - v[x]
            uint8_t carry;
            if(chip->v[y] >= chip->v[x]) carry = 1;
            else carry = 0;
            chip->v[x] = chip->v[y] - chip->v[x];
            chip->v[0xF] = carry;
        }
            break;

        case 0x000E: {//0x8XYE set v[0xF] to the value of v[x] MSB. shift v[x] left by 0x01
            uint8_t msb = (chip->v[y] & 0x80) >> 7;
            chip->v[x] = chip->v[y] << 0x01;
            chip->v[0xF] = msb;
        }
            break;

        default:
            break;
        }
        break;
        
    case 0x9000: //Skip next instruction if register x is not equal to register y
        if(chip->v[x] != chip->v[y])
        {
            chip->PC += 2;
        }
        break;
    
    case 0xA000: //Set I to an address in memory
        chip->I = nnn;
        break;

    case 0xB000: //jump with offset
        chip->PC = nnn + chip->v[0x0];
        break;

    case 0xC000:
        chip->v[x] = rand() & nn;
        break;
    
    case 0xD000: //Draw. modifies the back buffer in the chip8 struct. its copied to the SDL texture in the draw() function and is presented 60 times a second in _60hz()
        int xcoord = chip->v[x] % 64;
        int ycoord = chip->v[y] % 32;
        uint8_t pixel;

        chip->v[0xF] = 0;

        for(int height = 0; height < n; height++)
        {
            pixel = chip->memory[chip->I + height];
            for(int X = 0; X < 8; X++)
            {
                if((pixel & (0x80 >> X)) != 0)
                {
                    if((chip->display[((xcoord + X) % 64) + (((ycoord + height) % 32) * 64)]) == 1) // (xcoord + X + ((ycoord + height) * 64))
                    {
                        chip->v[0xF] = 1;
                    }

                    (chip->display[((xcoord + X) % 64) + (((ycoord + height) % 32) * 64)]) ^= 1;
                }
            }
        }
        draw(tex, chip, ren);

        break;

    case 0xE000:
        switch(nn)
        {
            case 0x009E: //0xEX9E skip instruction if key in v[x] is pressed
                if(chip->keyboard[chip->v[x]] == 1)
                {
                    chip->PC += 2;
                }
                break;

            case 0x00A1: //0x0EXA1 skip instruction if key in v[x] is not pressed
                if(chip->keyboard[chip->v[x]] == 0)
                {
                    chip->PC += 2;
                }
                break;

            default:
                break;
        }

        break;
    
    case 0xF000:
        switch(nn)
        {
            case 0x0007: //v[x] is set to delay timer
                chip->v[x] = chip->delayTimer;
                break;
            case 0x0015: //delay timer is set to v[x]
                chip->delayTimer = chip->v[x];
                break;
            case 0x0018: //sound timer is set to v[x]
                chip->soundTimer = chip->v[x];
                break;
            case 0x001E: //v[x] is added to index
                chip->I = chip->I + chip->v[x];
                break;
            case 0x000A: //block execution until a key is pressed
                keypressed = 0;
                for(int i = 0; i < 16; i++)
                {
                    if(chip->keyboard[i] == 1)
                    {
                        keypressed = 1;
                        chip->v[x] = i;
                    }
                }
                if(keypressed == 0)
                {
                    chip->PC -= 2;   
                }
                break;
            case 0x0029:
                chip->I = chip->v[x] * 5;
                break;
            case 0x0033:
                chip->memory[chip->I] = (chip->v[x] / 100);
                chip->memory[chip->I + 1] = (chip->v[x] / 10) % 10;
                chip->memory[chip->I + 2] = (chip->v[x] % 10);
                break;
            case 0x0055: {
                for(int j = 0; j <= x; j++)
                {
                    chip->memory[chip->I] = chip->v[j];
                    chip->I++;
                }
            }
                break;
            case 0x0065: {
                for(int j = 0; j <= x; j++)
                {
                    chip->v[j] = chip->memory[chip->I];
                    chip->I++;
                }
            }
                break;

            default:
                break;
        }

        break;

    default:
        break;
    }

}

uint8_t loadRom(char *file, chip8 *chip)
{
    FILE *fp = fopen(file, "rb");
    //Seek end of file and assign size to the position of the cursor. Re-seek the cursor to the beginning
    fseek(fp, 0, SEEK_END);
    unsigned int size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if(fread(chip->memory + 0x200, sizeof(uint8_t), size, fp) > 0) //Store the file in Chip-8's memory
    {
        return 1;
    }

    return 0;
}

void draw(SDL_Texture *tex, chip8 *chip, SDL_Renderer *ren)
{
        uint32_t pixels[64 * 32];
        for(int i = 0; i < 2048; i++)
        {
            if(chip->display[i] == 1)
            {
                pixels[i] = UINT32_MAX;
            }
            else if(chip->display[i] == 0)
            {
                pixels[i] = 0x00;
            }
        }

        SDL_UpdateTexture(tex, NULL, pixels, 64 * sizeof(uint32_t));    
}

void _60hz(chip8 *chip, SDL_Texture *tex, SDL_Renderer *ren)
{
    Uint64 now = SDL_GetPerformanceCounter();
    Uint64 freq = SDL_GetPerformanceFrequency();

    double delta = (double)(now - last_counter) / (double)freq;
    last_counter = now;

    timer_accumulator += delta;

    const double timer_interval = 1.0 / 60.0;

    while (timer_accumulator >= timer_interval)
    {
        if (chip->delayTimer > 0)
            chip->delayTimer--;

        if (chip->soundTimer > 0)
            chip->soundTimer--;

        timer_accumulator -= timer_interval;

        SDL_RenderClear(ren);
        SDL_RenderTexture(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
    }

    return;
}