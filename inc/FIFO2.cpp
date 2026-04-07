// FIFO2.cpp
// Runs on MSPM0G3507
// C++ class implementing a statically allocated FIFO queue
// Uses decrementing index implementation (different from textbook)
// Student names: Satvik Chawla, Shane Nguyen
// Last modification date: 4/7/2026

#include "../inc/FIFO2.h"
#include "../inc/ST7735.h"

// Constructor: initialize queue to empty
Queue::Queue(){
  PutI = 0;
  GetI = 0;
}

// Returns true if the queue has no elements
bool Queue::IsEmpty(void){
  return (PutI == GetI);
}

// Returns true if the queue is at capacity (FIFOSIZE-1 elements)
bool Queue::IsFull(void){
  // Check if the next Put position would collide with GetI
  return ((PutI - 1 + FIFOSIZE) % FIFOSIZE) == GetI;
}

// Put one element into the queue
// Returns false if the queue is full, true on success
bool Queue::Put(char x){
  if(IsFull()) return false;
  Buf[PutI] = x;
  PutI = (PutI - 1 + FIFOSIZE) % FIFOSIZE;
  return true;
}

// Get one element from the queue (oldest first)
// Returns false if the queue is empty, true on success
bool Queue::Get(char *pt){
  if(IsEmpty()) return false;
  *pt = Buf[GetI];
  GetI = (GetI - 1 + FIFOSIZE) % FIFOSIZE;
  return true;
}

// Print all elements in the queue from oldest to newest
// Used for testing with main1R
void Queue::Print(void){
  int i = GetI;
  while(i != PutI){
    ST7735_OutChar(Buf[i]);
    i = (i - 1 + FIFOSIZE) % FIFOSIZE;
  }
  ST7735_OutChar('\n');
}
