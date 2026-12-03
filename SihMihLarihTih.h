#pragma once
#include "5.7.h"
#include <cmath>
#include "SihMihLarihTih.h"

inline bool containsWord(const DynamicArray<string>& words, const string& word)
{
    for (int i = 0; i < words.getCount(); ++i)
    {
        if (words[i] == word)
        {
            return true;
        }
    }

    return false;
}

inline double similarityScore(const Document& first, const Document& second)
{
    DynamicArray<string> first_document_words;
    DynamicArray<string> second_document_words;
    WordBuffer words;

    for (int line = 1; line <= first.getLineCount(); ++line)//adding words into the first document words array
    {
        words.processSentence(first.getLine(line)->text);

        for (int i = 0; i < words.getWordCount(); i++)
        {
            const string& word = words.getWord(i);
            if (!containsWord(first_document_words, word))
            {
                first_document_words.push(word);
            }
        }
    }

    int shared_document_words = 0;

    for (int line = 1; line <= second.getLineCount(); ++line)
    {
        words.processSentence(second.getLine(line)->text);

        for (int i = 0; i < words.getWordCount(); i++)
        {
            const string& word = words.getWord(i);
            if (containsWord(second_document_words, word))//adds word into the second dcument words array, if words repeat then its skipped
            {
                continue;
            }

            second_document_words.push(word);
            if (containsWord(first_document_words, word))//check if it exists in first document words, if yes then shared words incerement
            {
                shared_document_words++;
            }
        }
    }


    if (first_document_words.getCount() + second_document_words.getCount() - shared_document_words == 0)
    {
        return 0.0;
    }

    return double(shared_document_words) / (first_document_words.getCount() + second_document_words.getCount() - shared_document_words);
}

//build shingle for the document
inline void buildShingles(const Document& document, DynamicArray<string>& shingles, HashMap<string, bool>& shingle_set)
{
    WordBuffer words;
    string secondWord;
    string thirdWord;

    for (int line = 1; line <= document.getLineCount(); ++line)
    {
        words.processSentence(document.getLine(line)->text);
        const DynamicArray<string>& tokens = words.getTokens();

        for (int i = 0; i < tokens.getCount(); ++i)
        {
            const string& firstWord = tokens[i];

            if (!thirdWord.empty())
            {
                string shingle = thirdWord + " " + secondWord + " " + firstWord;
                //store each distinct shingle in both containers
                if (shingle_set.find(shingle) == nullptr)
                {
                    shingle_set.insert(shingle, true);
                    shingles.push(shingle);
                }
            }

            thirdWord = secondWord;
            secondWord = firstWord;
        }
    }

}

//calculate two hashes that give each word a starting value and a step
//use the same hashes when adding and checking a word so both use the same positions
inline void getBloomHashes(const string& word, unsigned long long& first_hash, unsigned long long& second_hash)
{
    first_hash = 2166136261;
    second_hash = 5381;

    for (unsigned char ch : word)
    {
        first_hash = ((first_hash ^ ch) * 16777619) % 4294967296;
        second_hash = second_hash * 33 + ch;
    }

    if (second_hash % 2 == 0)
    {
        second_hash++;
    }
}

inline void addBloomWord(DynamicArray<bool>& bloom_filter, const string& word, int hash_count)
{
    int bit_count = bloom_filter.getCount();
    unsigned long long first_hash;
    unsigned long long second_hash;
    getBloomHashes(word, first_hash, second_hash);

    for (int hash = 0; hash < hash_count; hash++)
    {
        int position = (first_hash + hash * second_hash) % bit_count;
        bloom_filter[position] = true;
    }
}

inline void buildShingleBloom(const DynamicArray<string>& shingles, DynamicArray<bool>& bloom)
{
    int bitCount = 10 * shingles.getCount();

    for (int i = 0; i < bitCount; i++)
    {
        bloom.push(false);
    }

    for (int i = 0; i < shingles.getCount(); i++)
    {
        addBloomWord(bloom, shingles[i], 7);
    }
}

inline bool shingleMightContain(const DynamicArray<bool>& bloom_filter,
    const string& shingle_to_check, int hash_count = 7)
{
    int bit_count = bloom_filter.getCount();
    if (bit_count == 0)
    {
        return false;
    }

    unsigned long long first_hash;
    unsigned long long second_hash;
    getBloomHashes(shingle_to_check, first_hash, second_hash);

    for (int hash = 0; hash < hash_count; hash++)
    {
        int position = (first_hash + hash * second_hash) % bit_count;
        if (!bloom_filter[position])
        {
            return false;
        }
    }

    return true;
}

inline void shingleContainment(const DynamicArray<string>& source_shingles, const DynamicArray<bool>& target_bloom_filter, HashMap<string, bool>& target_exact_set, double& bloom_score, double& exact_score)
{
    //target_bloom_filter stores true or false at each position
    //target_exact_set stores each distinct target shingle as a key

    int shingle_count = source_shingles.getCount();
    if (shingle_count == 0)
    {
        return;
    }
    bloom_score = 0.0;
    exact_score = 0.0;


    int bloom_hits = 0;
    int exact_hits = 0;

    for (int i = 0; i < shingle_count; i++)
    {
        const string& shingle_to_check = source_shingles[i];


        //check bloom filter to see if there is hit
        if (shingleMightContain(target_bloom_filter, shingle_to_check))
        {
            bloom_hits++;
        }

        //check the targets exact set
        if (target_exact_set.find(shingle_to_check) != nullptr)
        {
            exact_hits++;
        }
    }

    bloom_score = double(bloom_hits) / shingle_count;
    exact_score = double(exact_hits) / shingle_count;
}

inline void similarityScore(const DynamicArray<string>& first_shingles,
    const DynamicArray<bool>& first_bloom_filter, HashMap<string, bool>& first_exact_set,
    const DynamicArray<string>& second_shingles,
    const DynamicArray<bool>& second_bloom_filter, HashMap<string, bool>& second_exact_set,
    double& bloom_score, double& exact_score)
{
    shingleContainment(first_shingles, second_bloom_filter, second_exact_set, bloom_score, exact_score);

    double reverse_bloom_score;
    double reverse_exact_score;

    shingleContainment(second_shingles, first_bloom_filter, first_exact_set, reverse_bloom_score, reverse_exact_score);

    if (reverse_bloom_score > bloom_score)
    {
        bloom_score = reverse_bloom_score;
    }

    if (reverse_exact_score > exact_score)
    {
        exact_score = reverse_exact_score;
    }
}
