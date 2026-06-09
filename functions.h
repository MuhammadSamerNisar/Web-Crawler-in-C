// functions.h
#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <stdio.h> 
#include <stdlib.h>
#include <string.h> 
#include <curl/curl.h> 
#include <ctype.h>
#include <pthread.h>
#include <unistd.h>
// #include <linux/time.h>

#define MAX_BOOKS 3
#define MAX_THREADS 16
#define MAX_WORD_LENGTH 100

struct Buffer {
   char* bookData; 
   char* fileName; 
   size_t size; 
}; 

// Global statistics structures
struct GlobalStats {
   int totalWords;
   int totalSentences;
   int totalPalindromes;
   int characterFreq[26];
   int wordsPerBook[MAX_BOOKS];
   int sentencesPerBook[MAX_BOOKS];
};

// Thread work data structure
struct ThreadData {
   int threadId;
   int chunkSize;
   char* textData;
   size_t dataSize;
   int bookIndex;
   
   // Local results
   int localWords;
   int localSentences;
   int localPalindromes;
   int localCharFreq[26];
};

// Global variables
extern struct Buffer booksBuff[MAX_BOOKS];
extern struct GlobalStats globalStats;
extern pthread_mutex_t statsMutex;
extern int numBooks;

// Function declarations
size_t write_data(void* ptr, size_t size, size_t nmemb, FILE* stream);
void fetchBooks(char* file_path);
void processBooks(int num_threads, int chunk_size);
void* processChunk(void* arg);

// Statistics functions
void wordsPerUrl();
int palindromes();
void sentencesPerUrl();
void characterFrequency();
void printStatistics();

// Buffer management
void fillBuffer(int i, size_t file_size, char* file_name);
void freeBuffer();

// Helper functions
int isWordSeparator(char c);
int is_palindrome(const char *word);
void initGlobalStats();
void mergeThreadResults(struct ThreadData* threadData);

#endif