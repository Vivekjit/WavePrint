#include "raylib.h"
#include <fftw3.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>
#include <mutex>//a lock 
#include <unordered_map>
#include <string>




#define MINIAUDIO_IMPLEMENTATION
#include "../libs/miniaudio.h"

using namespace std ;
//--STATE MANAGEMENT ---
enum AppState {
    IDLE ,RECORDING ,NAMING ,LISTENING
};

AppState currentState =IDLE;
vector<unsigned long>tempHashes ;
string inputName ="";

std::unordered_map<unsigned long, std::string> songDB;
// STATE MANAGEMENT
bool isRecording = false;
bool isListening = false;
std::string currentSongName = "Test Song 1"; 
int matchCount = 0; // How many fingerprints matched?



struct Peak {
    int frame;
    int freq;

};
vector<Peak> starMap ;
int currentFrame =0;



const int SCREEN_WIDTH = 1000;
const int SCREEN_HEIGHT = 600;
const int FFT_SIZE =512;
const int SAMPLING_RATE =44100;//44.1KHZ


vector<float> audioBuffer (FFT_SIZE,0.0f);//init everyvalue to zero 

mutex bufferMutex;//Prevents Tearing 

void data_callback(ma_device * pDevice,void *pOutput ,const void *pInput , ma_uint32 frameCount  ){

    const float* micInput = (const float*)pInput;

    //LOCK THE GATE SO THE VISUALIZER DOESNT TOUCH THE DATA

    lock_guard<mutex>lock (bufferMutex);

    //copy the incoming mic data

    for(int i =0;i< frameCount;i++){
        //just copy the data 

        if(i<FFT_SIZE){
            audioBuffer[i]=micInput[i];
        }
    }

    // ADD THIS TEMPORARILY:
    static int counter = 0;
    if (counter++ % 100 == 0) { // Print only once every 100 chunks so it doesn't flood
        std::cout << "Mic Active: Recieved " << frameCount << " frames" << std::endl;
    }

}

unsigned long genearateHash (int f1 , int f2, int delta ){//HASH GENERATOR 
    //bit shifting 

    //freq1 | freq2 | timedekta 

    return (f1<<20)|(f2<<8)|delta;
}




//now we got the data, so now we need to set the visualizer 

//Handling the input 

void HandleNamingInput(){

    int key =GetCharPressed();
    while(key>0){
        //Only allow valid charS

        if ((key >= 32) && (key <= 125) && (inputName.length() < 20)) {
            inputName += (char)key;
        }

        key =GetCharPressed();//check for the next key presseed
    }

    //Backspace handling 
    if (IsKeyPressed(KEY_BACKSPACE)) {
        if (inputName.length() > 0) {
            inputName.pop_back();
        }
    }
    if (IsKeyPressed(KEY_ENTER)) {
        if (inputName.length() > 0) {
            // MOVE FROM WAITING ROOM TO DATABASE
            for (unsigned long hash : tempHashes) {
                songDB[hash] = inputName;
            }
            
            std::cout << "Saved " << tempHashes.size() << " fingerprints for: " << inputName << std::endl;
            
            // RESET EVERYTHING
            tempHashes.clear();
            inputName = "";
            currentState = IDLE;
        }
    }

}

int main(){

     // 1. SETUP RAYLIB
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Digital Ear - Phase 1: Spectrum Analyzer");
    SetTargetFPS(60);
    
    //WE HAVE SET UP THE SCREEN , NOW THE DATA AHS TO BE ANALYSED 
    //autio freq-->complex numbers through fft
    // 'in' is what we give FFT, 'out' is what it gives back (Complex Numbers)

    fftw_complex* in =(fftw_complex*) fftw_malloc (sizeof(fftw_complex)*FFT_SIZE);//allocating the array of that size,,,llly 
    fftw_complex* out = (fftw_complex*) fftw_malloc(sizeof(fftw_complex) * FFT_SIZE);
    fftw_plan plan = fftw_plan_dft_1d(FFT_SIZE, in, out, FFTW_FORWARD, FFTW_ESTIMATE);

    //Setting up the miniaudio
    ma_device_config config =ma_device_config_init(ma_device_type_capture);//geting the audio
    config.capture.format =ma_format_f32;//32 bit float type required 
    config.capture.channels=1;//apparently mono sound is easy to analyse 
    config.sampleRate =SAMPLING_RATE;
    config.dataCallback = data_callback;   // Tell it which function to call

    ma_device device;
    if (ma_device_init(NULL, &config, &device) != MA_SUCCESS) {
        std::cerr << "Failed to start microphone!" << std::endl;
        return -1;
    }
    ma_device_start(&device);//gets the data from the mic 

    //--NOW COMES THE MAIN LOOP , YEAAHHH

    while (!WindowShouldClose()){

          currentFrame++;
        //preping the data 
        {
            // Lock the gate, copy audio to FFT input, unlock quickly
            std::lock_guard<std::mutex> lock(bufferMutex);
            for (int i = 0; i < FFT_SIZE; i++) {
                in[i][0] = audioBuffer[i]; // Real part (Audio sample)
                in[i][1] = 0.0;            // Imaginary part (0 for audio)
            }
        }

        //execute the math

        fftw_execute(plan);


        //draw the visuals


        //---THE CONTROLS FOR LISTENING AND RECORDING------

       // --- CONTROLS & STATE MACHINE ---
        
        // 1. STATE: IDLE (Waiting for command)
        if (currentState == IDLE) {
            if (IsKeyDown(KEY_R)) {
                currentState = RECORDING;
                tempHashes.clear(); // Clear the waiting room
            }
            if (IsKeyDown(KEY_L)) {
                currentState = LISTENING;
                matchCount = 0;
            }
        }

        // 2. STATE: RECORDING (Hold R)
        if (currentState == RECORDING) {
            if (IsKeyUp(KEY_R)) {
                // User let go of R -> Time to name it!
                currentState = NAMING;
                inputName = ""; // Clear input box
            }
        }

        // 3. STATE: LISTENING (Hold L)
        if (currentState == LISTENING) {
            if (IsKeyUp(KEY_L)) {
                currentState = IDLE;
                matchCount = 0;
            }
        }

        // 4. STATE: NAMING (Typing)
        if (currentState == NAMING) {
            HandleNamingInput();
        }


        






        BeginDrawing ();
        ClearBackground(BLACK);
        DrawText("", 20, 20, 20, LIGHTGRAY);//appears over the screen
        //every peak freq is indentified by a bar

        //---DRAW THE UI------
        DrawText(TextFormat("Database Size: %i signatures", (int)songDB.size()), 20, SCREEN_HEIGHT - 40, 20, WHITE);
        
        if (matchCount > 5) { // Threshold to avoid false positives
            DrawText("MATCH FOUND!", SCREEN_WIDTH/2 - 100, 100, 40, YELLOW);
            DrawText(currentSongName.c_str(), SCREEN_WIDTH/2 - 80, 150, 30, WHITE);
        }


        int numBars =FFT_SIZE/2;
        float cellWidth=(float)SCREEN_WIDTH/numBars;

        vector<float>magnitudes (numBars) ;

        for (int i=0; i < numBars; i++){
            float real = out[i][0];
            float im = out[i][1];
            magnitudes[i] = sqrt(real*real + im*im);
        }

        //now draw and find the peaks //have to be verryyy fast
        for(int i=0;i<numBars;i++){
            float mag=magnitudes[i];


            //Draw the spectrum bar
            float height=mag*200.0f;
            if(height> SCREEN_HEIGHT)height =SCREEN_HEIGHT;
            DrawRectangle(
                i * cellWidth, SCREEN_HEIGHT - height, 
                (int)cellWidth - 1, height, 
                ColorFromHSV((float)i/numBars * 360, 1.0f, 1.0f)//This creates the spectrum of color 
            );

            //Now we will USE THE BRAIN LOGIC TO ,compare the nearby freqs

          

            if(i>5 && i< numBars-5){
                float prev = magnitudes[i-1];
                float next = magnitudes[i+1];

                //now we keep the threshold 
                if(mag > 2.0f && mag > prev && mag > next ){
                    //Found a fingerprint point 

                    DrawCircle(
                        i * cellWidth + (cellWidth/2), 
                        SCREEN_HEIGHT - height - 5, 
                        3, 
                        RED
                    );

                    Peak p;
                    p.frame =currentFrame;
                    p.freq=i;//this index is the frequency
                    starMap.push_back(p);
                }

            }


        }
        

        //NOW WE CREATE THE FINGERPRINT VISUALISER 

        int numStars =starMap.size();
        //look at the recent stars ..iterate back 
        for (int i=numStars-1 ; i>=0;i--){
            Peak anchor=starMap[i];

            // Only look at stars that are still on screen (simulated time)
            // Let's pretend 1 frame = 1 pixel of "scrolling" for visualization

            int age =currentFrame-anchor.frame;
            if(age> 200)continue;//to old , ignore

            //search for pairs , look for the other starts what heappened after this 

            for (int j=i+1;j<numStars;j++){
                Peak target =starMap[j];

                int timeDelta =target.frame - anchor.frame;//calculate the time diff
                if(timeDelta>=10 && timeDelta <=50){


                    //FOUND A PAIR ! THIS IS The fingerprint !
                    //Draw a line connecetting them

                    //we visualise time as a verticlal height , just for the sake of it lamo 

                    float x1=anchor.freq * cellWidth + (cellWidth/2);
                    float x2 = target.freq * cellWidth + (cellWidth/2);

                    DrawLine (x1,SCREEN_HEIGHT/2,x2,SCREEN_HEIGHT/2+50 ,GREEN);

                    //genearate the ahsh

                    unsigned long hash=genearateHash(anchor.freq, target.freq, timeDelta);

                //LOGIC BRANCH : RECORD VS LISTEN 

                    if (currentState == RECORDING) {
                        // Don't save to DB yet! Save to Waiting Room.
                        tempHashes.push_back(hash);
                    } 
                    else if (currentState == LISTENING) {
                        // Query the Database
                        if (songDB.count(hash)) {
                            matchCount++;
                            currentSongName = songDB[hash]; // Update the display name
                            
                            // Visuals
                            DrawCircle(x1, SCREEN_HEIGHT/2, 5, YELLOW);
                            DrawLine(x1, SCREEN_HEIGHT/2, x2, SCREEN_HEIGHT/2 + 50, YELLOW);
                        }
                    }


                }


            }



        }
        if (starMap.size() > 1000) {
            starMap.erase(starMap.begin(), starMap.begin() + 200);
        }
        // --- UI OVERLAY ---
        if (currentState == RECORDING) {
            DrawText("REC", 20, 20, 40, RED);
            DrawText(TextFormat("Capturing: %i fingerprints", (int)tempHashes.size()), 100, 25, 20, WHITE);
        }
        else if (currentState == NAMING) {
            DrawRectangle(200, 200, 600, 200, DARKGRAY);
            DrawText("RECORDING FINISHED!", 220, 220, 20, WHITE);
            DrawText("Type Song Name & Press ENTER:", 220, 260, 20, LIGHTGRAY);
            
            // Draw the text box
            DrawRectangle(220, 300, 560, 50, BLACK);
            DrawText(inputName.c_str(), 230, 310, 30, GREEN); // The typing appears here
        }
        // else if (currentState == LISTENING) {
        //     DrawText("LISTENING...", 20, 20, 40, GREEN);
        //     if (matchCount > 5) {
        //          DrawText("MATCH FOUND:", SCREEN_WIDTH/2 - 100, 100, 30, YELLOW);
        //          DrawText(currentSongName.c_str(), SCREEN_WIDTH/2 - 80, 150, 40, WHITE);
        //     }
        // }
        else {
            DrawText("HOLD 'R' to Record | HOLD 'L' to Listen", 20, 20, 20, GRAY);
        }


        EndDrawing();
    }


    // --- CLEANUP ---
    ma_device_uninit(&device);
    fftw_destroy_plan(plan);
    fftw_free(in);
    fftw_free(out);
    CloseWindow();

    return 0;

}