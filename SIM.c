// Jake Becks
// EEL4657
// Project 1 - Cache simulator

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <ctype.h>
#include <limits.h>

const unsigned long long EMPTY = ULLONG_MAX;        //used to initialize the cache_tags cant set to 0 bc a tag might actually be 0

int hit = 0, miss = 0, reads = 0, writes = 0;        //globals for the metrics we want to track
int assoc;                                          //need this as global to pass the arrays, as the columns need to be set for functions in 2D arrays


void LRU_Update_policy( long long int cache_tags[][assoc], int setIndex, long long int tag, int assoc, int repPolicy, int wriPolicy, int metaData[][assoc], char op);
void FIFO_Update_policy( long long int cache_tags[][assoc], int setIndex, long long int tag, int assoc, int repPolicy, int wriPolicy, char op, int metaData[][assoc]);



int main(int argc, char* argArr[]){        //take in the string and parse the input when starting code

    if(argc != 6)
    {
        printf("Expected (cacheSize) (Associativity) (Repl Policy) (WriteBackPolicy) (TraceFile)");
        return 1;
    }

    int cache_size = atoi(argArr[1]);       // get the second arg argument for cache size
    assoc = atoi(argArr[2]);            // third is the assocativity
    int repPolicy = atoi(argArr[3]);            // fouth is replacement policy 0 for LRU, 1 for FIFO
    int wriPolicy = atoi(argArr[4]);            // fifth is the write policy
    char *traceFile = argArr[5];            // sixth is the trace file name
    int block_size = 64;

    FILE *filePointer = fopen(traceFile, "r");
    char line[256];

    int total_blocks = cache_size / 64;
    int numSets = total_blocks / assoc;

    

    //initization              |set Index|       |way|
    long long int cache_tags[numSets][assoc];      // 2D array of the cache num rows is the number of sets, and columns are its associativity, store the tags
    int metaData[numSets][assoc];        // 2-D array for the dirty bit, stores the meta data

    if(filePointer == NULL)
    {
        printf("Error getting file");       //warn if cant find file
        return 1;
    }

    for(int i = 0; i < numSets; i++)
    {
        for(int j = 0; j < assoc; j++)
        {
            cache_tags[i][j] = EMPTY;       //initialize entire cache to EMPTY = MAX unsigned value ie 0xFFFFFFF
            metaData[i][j] = 0;             //initialize everything to clean = 0
        }
    }



    //fgets(line, sizeof(line), filePointer);   check to make sure i got first line of file
    //printf("first line is %s", line);

    while(fgets(line, sizeof(line), filePointer))
    {
        char *token = strtok(line, " ");                            //use strtok to get the first char part of each line
        char op = token[0];
        if(op == 'w')   op = 'W';       //incase i forgot to make op capital in the extra test sets i made
        if(op == 'r')   op = 'R';           
        
        token = strtok(NULL, " ");                                  // move to address
        if (token == NULL) continue;            
        char* address_nonLLI = token;                               //get second part(address) of each line

        long long int address = strtoll(address_nonLLI, NULL, 0);   //convert address to long long int for cache hit calculation



        // Cache size 64 Blocks = 2^6, divide by 6 to get offset
        
        unsigned long long int block_num = address / block_size;    // block_num is the byte in that block = add / block size(64)                           // numSets = size_of_Cache / 64
        int setIndex = block_num % numSets;                           // set number = ((address)/block_size) % numSets
        unsigned long long int tag = block_num / numSets;           // tag address = address / block_size

        //now that we have the tag and setIndex we can check for cache hits and misses and replace as the policy intends
        //use cache_tags - the 2D array to check for hits and misses, iterate through all levels ie level 1 and 2 for 2 way

            //search for a hit
            int hit_spot = -1;      //if hit_spot stays at -1 then we have a miss and never found it in the cache

            for(int i = 0; i < assoc; i++)
            {
                if(cache_tags[setIndex][i] == tag)
                {
                    hit_spot = i;                   //update hit_spot to the place that we found a hit for the cache rep policy
                }
            }



            //CODE BELOW IS FOR HITS
            if(hit_spot != -1)      //check if we have a hit------------------------------------------------------
            {
                // policy LRU
                //printf("\nThis IS A HIT\n");

                if(repPolicy == 0){
                LRU_Update_policy(cache_tags, setIndex, tag, assoc, repPolicy, wriPolicy, metaData, op);        //only need to adjust cache on LRU hit
                }

                else{
                    if(wriPolicy == 0 && op == 'W') writes++;   //we have write-though policy immediatly write to both cache and mem
                    if(wriPolicy == 1 && op == 'W'){
                        metaData[setIndex][hit_spot] = 1;       //only need to write if we need to evict, check metadata for that information
                    }
                }
                hit++;
                continue;
                
                
            }

            //CODE ABOVE IS FOR HITS------------------------------------------------------------------------------




            //we keep track of memory writes only during an eviction and using the metaData array and only write back to memory on eviction for write-back
            // Is it Compulsory, Capacity or Conflict LRU BLOCK FOR A MISS

            //Code below means we are using LRU and need to write back if we evict.
            //For my code the front is the MRU and last element is the LRU
            // ie for assoc = 2 = [0][1] = [MRU][LRU]           for assoc = 4 = [MRU][2nd][3rd][LRU]
            // for writing using write-back we should check the metaData array and the last element that gets evicted
            
            if((repPolicy == 1) && (hit_spot == -1))    //we got a miss and FIFO
            {
                FIFO_Update_policy(cache_tags, setIndex, tag, assoc, repPolicy, wriPolicy, op, metaData);        //only need to use basic FIFO for cache miss
                miss++;

            }

            if((hit_spot == -1) && (repPolicy == 0)){   // LRU and miss
            
                int empty = -1;
                reads++;


                //printf("\nThis IS A MISS----------\n" );

                //LRU must use dirt bit/ meta-data array to keep track of writes and reads


                for(int k = 0; k < assoc; k++)      //loop to go through the entire cache levels of associativity at the setIndex we are currently in
                {
                    if(cache_tags[setIndex][k] == EMPTY)        //this loop is to find the first EMPTY space in the array
                    {
                        empty = k;      //check for an empty space
                        break;

                    }
                }

                

                if(empty != -1){                                    // find the nearest EMPTY spot to insert in the cache -1 means we didnt find an empty and is a full cache
                    for(int q = empty; q > 0 ; q-- )                //loop to move everything over in the cache and insert the newest item at the front of set
                    {
                        cache_tags[setIndex][q] = cache_tags[setIndex][ q - 1];             //move everuthing over, go in reverse to protect bounds
                        metaData [setIndex][q] = metaData[setIndex][ q - 1];    //  :(
                    }
                    cache_tags[setIndex][0] = tag;              //place at the front
                    metaData[setIndex][0] = 0;                  //keep metaData accurate with cache

                    if(op == 'W' && wriPolicy == 1)     //write-back need metaData and we tried to write
                    {
                        metaData[setIndex][0] = 1;  //mark as dirty
                    }
        
                }
                else{       //move everything over, there is no empty spots remainging.

                    //before moving check if last item is a dirty item at eviction, if so then write-back to main memory
                    if((metaData[setIndex][assoc - 1] == 1) && wriPolicy == 1)  //this checks if dirt
                    {
                        //evict and increment write
                        writes++;
                    }

                    for(int q = assoc - 1; q > 0 ; q-- )
                    {
                        cache_tags[setIndex][q] = cache_tags[setIndex][ q - 1];
                        metaData [setIndex][q] = metaData[setIndex][ q - 1];    //  :(
                    }
                    cache_tags[setIndex][0] = tag;      //insert the newest element to the front of the array
                    metaData[setIndex][0] = 0;

                    if(op == 'W' && wriPolicy == 1)
                    {
                        metaData[setIndex][0] = 1;
                    }
                    
                }
                if(op == 'W' && wriPolicy == 0)
                {
                    writes++;       //we had a miss and need to write into memory using write-through
                }

                
                
                miss++;           //increment miss counter
            }                   
                
            

        //printf("\nset number: %d \ntagAddress: %lld\nBlock_num: %lld\n", setIndex, tag, block_num);
        //printf("Opperation: %c at Add: %lld\n\n", op, address);     //prints address and operation
        }




/*
    printf("        LRU      MRU\n\n");

    for(int i = 0; i < (numSets); i++)
    {
        printf("Set %d : ", i);
        for(int j = 0; j < assoc; j++)
        {
            printf("%lld      ", cache_tags[i][j]);

        }
        printf("\n");
    }
*/

    float ratio = ((float)hit / ((float)hit + (float)miss));
    float missRatio = 1 - ratio;

    
   
    printf("\n\n miss ratio %.5f\n", missRatio);
    printf("\n number of writes %d\n", writes);
    printf("\n number of reads %d\n\n\n", reads);
    
    fclose(filePointer);
    return 0;

}               //end of main is right here


void FIFO_Update_policy( long long int cache_tags[][assoc], int setIndex, long long int tag, int assoc, int repPolicy, int wriPolicy, char op, int metaData[][assoc]){


        //update with First-in First-out policy
        // we have a hit and do not need to update the cache
    
        //Update the cache on a miss
        

        reads++;


    
        if(op == 'W' && wriPolicy == 0) 
        {
            writes++;
        }
        int empty = -1;

        for(int k = 0; k < assoc; k++)      //loop to go through the entire cache levels of associativity at the setIndex we are currently in
        {
                    if(cache_tags[setIndex][k] == EMPTY)        //this loop is to find the first EMPTY space in the array
                    {
                        empty = k;
                        break;

                    }
        }

        //we have a miss and need to proceed with the same behavoir as the miss FIFO i was so lazy to take from main
        if(empty == -1) //no empty and need to move over
        {
            // write policy 1 is write-back and we need to handle writing on evictions
            if(wriPolicy == 1 && metaData[setIndex][assoc - 1] == 1 && cache_tags[setIndex][assoc - 1 != EMPTY])    //check we are not empty and writting if the end of array is a dirty bit
            {
                writes++;       //write back since we checked write-back and we detect last element dirty
            }
            for(int i = assoc - 1; i > 0; i--)
            {
                cache_tags[setIndex][i] = cache_tags[setIndex][i - 1];      //move cache and metadata over
                metaData[setIndex][i] = metaData[setIndex][i - 1];
            }
            cache_tags[setIndex][0] = tag;  //set first element to the newest one
            metaData[setIndex][0] = 0;
        }
        else{
            for(int i = empty; i > 0; i--)  //there was an empty and need to move everything over
            {
                cache_tags[setIndex][i] = cache_tags[setIndex][i - 1];
                metaData[setIndex][i] = metaData[setIndex][i - 1];
            }
            cache_tags[setIndex][0] = tag;
            metaData[setIndex][0] = 0;
        }

        if(op =='W' && wriPolicy == 1)
        {
            metaData[setIndex][0] = 1;
        }



}







void LRU_Update_policy( long long int cache_tags[][assoc], int setIndex, long long int tag, int assoc, int repPolicy, int wriPolicy, int metaData[][assoc], char op){

    //This block updates for the LRU policy for a cache hit
    //move everything over and add to front making the front the MRU and last element LRU
    // the below code is only invoked when we have a hit, got sloppy and made another LRU branch for the miss and too lazy to combine them


    int hitSpot = -1;

    for(int ass = 0; ass < assoc; ass++)
    {

        if(tag == cache_tags[setIndex][ass])
        {
            hitSpot = ass;      //find the spot of the hit
            //check if the operation is a W if so then we need to set the dirty bit as we have a write-hit

            if(wriPolicy == 1){
                if(op == 'W'){      //THIS MEANS WE HAVE MADE A WRITE/MODIFICATION on a hit or an address we already have in the cache
                    metaData[setIndex][ass] = 1;        //set the dirty bit
                }

            }
            else{
                if(op == 'W') writes++;     //increment write, write-through so dont care about metaData
            }



            break; 
        }
    }

        if(hitSpot < 0 ){
            return;     //we calculated hit but dont find it, error
        }


        if(hitSpot == 0) return;
        long long int keepTrackTag = cache_tags[setIndex][hitSpot];
        int keepTrackMetaData = metaData[setIndex][hitSpot];


        for(int i = hitSpot; i > 0; i--){
            cache_tags[setIndex][i] = cache_tags[setIndex][ i - 1];     //move everything over from the hit spot to maintain LRU and MRU ends of array
            metaData [setIndex][i] = metaData[setIndex][ i - 1];        //TO KEEP COHERENCE AMONG DIRT AND CLEAN DATA, THIS TOOK FOREVER TO FIND :(
        }
                            

    cache_tags[setIndex][0] = tag;                      //set the first element being the MRU element
    metaData[setIndex][0] = keepTrackMetaData;
    return;

}