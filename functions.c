#include "functions.h"

// Global variables
struct Buffer booksBuff[MAX_BOOKS];
struct GlobalStats globalStats;
pthread_mutex_t statsMutex = PTHREAD_MUTEX_INITIALIZER;
int numBooks = 0;


void initGlobalStats() {
   globalStats.totalWords = 0;
   globalStats.totalSentences = 0;
   globalStats.totalPalindromes = 0;

   for (int i = 0; i < 26; i++)
      globalStats.characterFreq[i] = 0;
   

   for (int i = 0; i < MAX_BOOKS; i++) {
      globalStats.wordsPerBook[i] = 0;
      globalStats.sentencesPerBook[i] = 0;
   }
}


void fillBuffer(int i, size_t file_size, char *file_name) {
   // Setting fileName 
   booksBuff[i].fileName = (char *)malloc(strlen(file_name) + 1);
   strcpy(booksBuff[i].fileName, file_name);

   // Setting size (or number of bytes read from the book)
   booksBuff[i].size = file_size;

   // Setting the book Data 
   booksBuff[i].bookData = (char *)malloc(file_size + 1);
   if (!booksBuff[i].bookData) {
      perror("Memory allocation failed");
      return;
   }

   FILE *fp = fopen(file_name, "rb");
   if (fp == NULL) {
      perror("Error opening file");
      return;
   }

   size_t bytes_read = fread(booksBuff[i].bookData, 1, file_size, fp);
   booksBuff[i].bookData[file_size] = '\0';
   fclose(fp);

   if (bytes_read != file_size) {
      printf("Warning: Only read %zu bytes out of %zu\n", bytes_read, file_size);
   }
}


void freeBuffer() {
   for (int i = 0; i < MAX_BOOKS; i++) {
      if (booksBuff[i].bookData) {
         free(booksBuff[i].bookData);
         booksBuff[i].bookData = NULL;
      }
      if (booksBuff[i].fileName) {
         free(booksBuff[i].fileName);
         booksBuff[i].fileName = NULL;
      }
   }
}


size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream) {
   return fwrite(ptr, size, nmemb, stream);
}


void fetchBooks(char *file_path) {
   CURL *curl;
   CURLcode res;

   FILE *file = fopen(file_path, "r");
   if (!file) {
      perror("Failed to open file!");
      return;
   }

   char url[200];
   char outFile[50];
   int i = 1;

   // Initialize booksBuff
   for (int j = 0; j < MAX_BOOKS; j++) {
      booksBuff[j].bookData = NULL;
      booksBuff[j].fileName = NULL;
      booksBuff[j].size = 0;
   }

   // Download books sequentially (we'll parallelize the processing)
   while (fgets(url, sizeof(url), file) && i <= MAX_BOOKS) {
      url[strcspn(url, "\n")] = '\0';
      sprintf(outFile, "Book%d.txt", i);

      curl = curl_easy_init();
      if (curl) {
         FILE *fp = fopen(outFile, "wb");

         if (!fp) {
            perror("Failed to open file!");
            continue;
         }

         // Setting the options 
         curl_easy_setopt(curl, CURLOPT_URL, url);
         curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
         curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
         curl_easy_setopt(curl, CURLOPT_USERAGENT, "libcurl-agent/1.0");
         curl_easy_setopt(curl, CURLOPT_HTTP_VERSION, CURL_HTTP_VERSION_1_1);
         curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
         curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

         // performing the HTTP request
         res = curl_easy_perform(curl);

         if (res != CURLE_OK) {
            fprintf(stderr, "Download failed for Book %d: %s\n", i, curl_easy_strerror(res));
         } else {
            fseek(fp, 0, SEEK_END);
            size_t size = ftell(fp);
            printf("Book %d downloaded successfully! Size: %zu bytes\n", i, size);

            if (size > 0) {
               fillBuffer(i - 1, size, outFile);
               numBooks++;
            }
         }
         fclose(fp);
         curl_easy_cleanup(curl);
      }
      i++;
   }

   fclose(file);
   printf("\nTotal books downloaded: %d\n", numBooks);
}

 
void processBooks(int num_threads, int chunk_size) {

   // Step 1: Setup
   pthread_t threads[MAX_THREADS];
   struct ThreadData threadData[MAX_THREADS];
   int threadCount = 0;

   // Step 2: Loop over each downloaded book
   // Create threads to process each book
   for (int bookIndex = 0; bookIndex < numBooks; bookIndex++) { 
      if (booksBuff[bookIndex].bookData == NULL)
         continue;

      size_t bookSize = booksBuff[bookIndex].size;
      char *bookData = booksBuff[bookIndex].bookData;

      // Calculate how many threads needed for this book
      // Step 3: Count words in book first
      size_t wordsInBook = 0;
      int inWord = 0;

      for (size_t i = 0; i < bookSize; i++) {
         if (!isWordSeparator(bookData[i])) {
            if (!inWord) {
               wordsInBook++;
               inWord = 1;
            }
         } else { 
            inWord = 0;
         }
      }

      // Step 4: Divide book into chunks (split by word count)
      // Decides how many words each thread should process (Both: User-defined & automatic) ? 
      size_t wordsPerThread = (chunk_size > 0) ? (size_t)chunk_size : (wordsInBook / num_threads + 1);
      size_t currentWordCount = 0;
      size_t chunkStart = 0;
      inWord = 0; 

      // Step 5: Loop through book and make chunks for threads
      for (size_t i = 0; i <= bookSize && threadCount < MAX_THREADS; i++) { 
         char c = (i < bookSize) ? bookData[i] : '\0';
         if (!isWordSeparator(c) && c != '\0') {
            if (!inWord) {
               currentWordCount++;
               inWord = 1;
            }
         } else {
            inWord = 0;
         }

         // If we've reached the word limit or end of book, create a thread
         if (currentWordCount >= wordsPerThread || i == bookSize) {
            // The following condtion avoids launching threads with zero characters (empty chunks)
            if (i > chunkStart || i == bookSize) {
               // Initialize thread data
               threadData[threadCount].threadId = threadCount;
               threadData[threadCount].bookIndex = bookIndex;
               threadData[threadCount].chunkSize = wordsPerThread;
               threadData[threadCount].dataSize = i - chunkStart;       // A substring 

               // Allocate and copy chunk data
               threadData[threadCount].textData = malloc(threadData[threadCount].dataSize + 1);
               memcpy(threadData[threadCount].textData, bookData + chunkStart, threadData[threadCount].dataSize);
               threadData[threadCount].textData[threadData[threadCount].dataSize] = '\0';

               // Initialize local stats
               threadData[threadCount].localWords = 0;
               threadData[threadCount].localSentences = 0;
               threadData[threadCount].localPalindromes = 0;
               for (int j = 0; j < 26; j++) {
                  threadData[threadCount].localCharFreq[j] = 0;
               }

               // Create thread
               if (pthread_create(&threads[threadCount], NULL, processChunk, &threadData[threadCount]) != 0) {
                  perror("Failed to create thread");
                  free(threadData[threadCount].textData);
                  continue;
               }

               threadCount++;
               chunkStart = i;         // the next chunk starts here
               currentWordCount = 0;   // resrt the word counter for the next chunk 

               // Step 6: Limit concurrent threads
               if (threadCount >= num_threads) {
                  // Wait for some threads to complete
                  for (int j = 0; j < num_threads; j++) {
                     pthread_join(threads[j], NULL);
                     free(threadData[j].textData);
                  }
                  threadCount = 0;
               }
            }
         }
      } // inner loop 
   } // outer loop


   // Step 7: Wait for remaining threads
   for (int i = 0; i < threadCount; i++) {
      pthread_join(threads[i], NULL);
      free(threadData[i].textData);
   }
}


void *processChunk(void *arg) {
   struct ThreadData *data = (struct ThreadData *)arg;

   // printf("Thread %d processing chunk of %zu bytes from book %d\n",
         //  data->threadId, data->dataSize, data->bookIndex + 1);

   // Process words
   int inWord = 0;
   for (size_t i = 0; i < data->dataSize; i++) {
      char c = data->textData[i];

      // Count words
      if (!isWordSeparator(c)) {
         if (!inWord) {
            data->localWords++;
            inWord = 1;
         }
      } else {
         inWord = 0;
      }

      // Count sentences
      if (c == '.' || c == '?' || c == '!') {
         data->localSentences++;
      }

      // Count character frequency
      if (isalpha(c)) {
         int index = tolower(c) - 'a';
         if (index >= 0 && index < 26) {
            data->localCharFreq[index]++;
         }
      }
   }

   // Count palindromes (need to tokenize)
   char *tempData = malloc(data->dataSize + 1);
   strcpy(tempData, data->textData);

   const char *delimiters = " \t\r\n.,;:!?\"'()[]{}";
   char *word = strtok(tempData, delimiters);

   while (word != NULL) {
      if (is_palindrome(word)) {
         data->localPalindromes++;
      }
      word = strtok(NULL, delimiters);
   }

   free(tempData);

   // Merge results with global statistics (thread-safe)
   mergeThreadResults(data);

   return NULL;
}


void mergeThreadResults(struct ThreadData *threadData) {
   pthread_mutex_lock(&statsMutex);

   // Update global statistics
   globalStats.totalWords += threadData->localWords;
   globalStats.totalSentences += threadData->localSentences;
   globalStats.totalPalindromes += threadData->localPalindromes;

   // Update per-book statistics
   globalStats.wordsPerBook[threadData->bookIndex] += threadData->localWords;
   globalStats.sentencesPerBook[threadData->bookIndex] += threadData->localSentences;

   // Update character frequency
   for (int i = 0; i < 26; i++) 
      globalStats.characterFreq[i] += threadData->localCharFreq[i];

   pthread_mutex_unlock(&statsMutex);
}


// Helper function to check if a character is a word separator
int isWordSeparator(char c) {
   return isspace(c) || ispunct(c);
}


// Check if a word is a palindrome (excluding single letters)
int is_palindrome(const char *word) {
   int len = strlen(word);
   if (len <= 1)
      return 0;

   int left = 0, right = len - 1;
   while (left < right) {
      if (tolower(word[left]) != tolower(word[right]))
         return 0;
      left++;
      right--;
   }
   return 1;
}


void printStatistics() {
   printf("\n=== FINAL STATISTICS ===\n");

   printf("\n--- Words Per URL ---\n");
   for (int i = 0; i < numBooks; i++) {
      if (booksBuff[i].fileName) {
         printf("%s: %d words\n", booksBuff[i].fileName, globalStats.wordsPerBook[i]);
      }
   }

   printf("\n--- Sentences Per URL ---\n");
   for (int i = 0; i < numBooks; i++) {
      if (booksBuff[i].fileName) {
         printf("%s: %d sentences\n", booksBuff[i].fileName, globalStats.sentencesPerBook[i]);
      }
   }

   printf("\n--- Character Frequency (A-Z, case-insensitive) ---\n");
   for (int i = 0; i < 26; i++) {
      printf("%c: %d\n", 'A' + i, globalStats.characterFreq[i]);
   }

   printf("\nTotal Words Across All Books: %d\n", globalStats.totalWords);
   printf("Total Sentences Across All Books: %d\n", globalStats.totalSentences);
   printf("Total Palindromes Found: %d\n", globalStats.totalPalindromes);
}


// Legacy function implementations for compatibility
void wordsPerUrl() {
   printf("\n--- Words Per URL ---\n");
   for (int i = 0; i < numBooks; i++) {
      if (booksBuff[i].fileName) {
         printf("%s: %d words\n", booksBuff[i].fileName, globalStats.wordsPerBook[i]);
      }
   }
}


int palindromes() {
   return globalStats.totalPalindromes;
}


void sentencesPerUrl() {
   printf("\n--- Sentences Per URL ---\n");
   for (int i = 0; i < numBooks; i++) {
      if (booksBuff[i].fileName) {
         printf("%s: %d sentences\n", booksBuff[i].fileName, globalStats.sentencesPerBook[i]);
      }
   }
}


void characterFrequency() {
   printf("\n--- Character Frequency (A-Z, case-insensitive) ---\n");
   for (int i = 0; i < 26; i++)
      printf("%c: %d\n", 'A' + i, globalStats.characterFreq[i]);
}