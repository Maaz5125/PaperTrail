#pragma once

#include "DataStructures.h"
#include "Document.h"
class WordBuffer
{
private:
    static const int MAX_WORDS = 1000;
    string words[MAX_WORDS];
    int wordCount = 0;
    DynamicArray<string> tokens;

public:
    bool processSentence(const string& text)
    {
        wordCount = 0;
        while (!tokens.empty())
        {
            tokens.pop();
        }

        string word;
        int length = static_cast<int>(text.size());

        //go one step past the text so the last word gets stored too
        for (int i = 0; i <= length; i++)
        {
            char ch = '\0';
            if (i < length)
            {
                ch = text[i];
            }

            if (ch >= 'A' && ch <= 'Z')
            {
                ch = ch - 'A' + 'a';
            }

            if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))
            {
                word += ch;
            }
            else if (!word.empty())
            {
                int index = 0;
                while (index < wordCount && words[index] != word)
                {
                    index++;
                }

                if (index == MAX_WORDS || !tokens.push(word))
                {
                    return false;
                }

                if (index == wordCount)
                {
                    words[wordCount] = word;
                    wordCount++;
                }
                word.clear();
            }
        }

        return true;
    }

    int getWordCount() const
    {
        return wordCount;
    }

    const string& getWord(int index) const
    {
        return words[index];
    }

    const DynamicArray<string>& getTokens() const
    {
        return tokens;
    }
};

inline bool has_word(const WordBuffer& words, const string& word)
{
    for (int i = 0; i < words.getWordCount(); i++)
    {
        if (words.getWord(i) == word)
        {
            return true;
        }
    }

    return false;
}

inline void update_index(const LineOperation& op, int fileId, BPlusTree<>& tree)
{
    if (fileId <= 0 || op.lineId <= 0 || op.type == "")
    {
        return;
    }

    SearchPosting posting{fileId, op.lineId};

    if (op.type == "insert")
    {
        WordBuffer nWord;
        if (!nWord.processSentence(op.newText))
        {
            return;
        }

        for (int i = 0; i < nWord.getWordCount(); i++)
        {
            tree.add_posting(nWord.getWord(i), posting);
        }
    }
    else if (op.type == "delete")
    {
        WordBuffer oBlockWords;
        if (!oBlockWords.processSentence(op.oldText))
        {
            return;
        }

        for (int i = 0; i < oBlockWords.getWordCount(); i++)
        {
            tree.remove_posting(oBlockWords.getWord(i), posting);
        }
    }
    else if (op.type == "edit")
    {
        WordBuffer oBlockWords;
        WordBuffer nWord;
        if (!oBlockWords.processSentence(op.oldText) || !nWord.processSentence(op.newText))
        {
            return;
        }

        //remove old words that disappeared
        for (int i = 0; i < oBlockWords.getWordCount(); i++)
        {
            const string& word = oBlockWords.getWord(i);
            if (!has_word(nWord, word))
            {
                tree.remove_posting(word, posting);
            }
        }

        //add new words that appeared
        for (int i = 0; i < nWord.getWordCount(); i++)
        {
            const string& word = nWord.getWord(i);
            if (!has_word(oBlockWords, word))
            {
                tree.add_posting(word, posting);
            }
        }
    }
}


//add new text from inserts and edits to the commit filter
inline void update_filter(BloomFilter& filter, const LineOperation& op)
{
    if (op.type != "insert" && op.type != "edit")
    {
        return;

    }

    WordBuffer nWord;
    if (!nWord.processSentence(op.newText))
    {
        return;
    }

    for (int i = 0; i < nWord.getWordCount(); i++)
    {
        filter.add_word(nWord.getWord(i));
    }
}

//merge two sorted posting lists into an empty list
inline bool merge_postings(const DynamicArray<SearchPosting>& left,
                           const DynamicArray<SearchPosting>& right,
                           DynamicArray<SearchPosting>& merged)
{
    int i = 0;//next posting in the left list
    int j = 0;//next posting in the right list

    //keep going while either list still has a posting
    while (i < left.getCount() || j < right.getCount())
    {
        SearchPosting posting;

        //take from the left if the right is done or the left pair comes first
        if (j == right.getCount() ||
            (i < left.getCount() && left[i] < right[j]))
        {
            posting = left[i];
            i++;
        }
        //take from the right if the left is done or the right pair comes first
        else if (i == left.getCount() || right[j] < left[i])
        {
            posting = right[j];
            j++;
        }
        else
        {
            //same fileid and lineid so keep one copy and move both indexes
            posting = left[i];
            i++;
            j++;
        }

        if (!merged.push(posting))
        {
            return false;
        }
    }

    return true;
}

//collect all postings for words that start with the prefix
inline bool collect_prefix(const BPlusTree<>& tree, const string& prefix, DynamicArray<SearchPosting>& matches)
{
    while (!matches.empty())
    {
        matches.pop();
    }

    DynamicArray<const BPlusEntry*> entries;
    if (!tree.scan_prefix(prefix, entries))
    {
        return false;
    }

    bool success = true;
    for (int i = 0; i < entries.getCount() && success; i++)
    {

        const DynamicArray<SearchPosting>& postings = entries[i]->postings;
        DynamicArray<SearchPosting> merged;
        success = merge_postings(matches, postings, merged);
        if (!success)
        {
            break;
        }

        while (!matches.empty())
        {
            matches.pop();
        }

        for (int j = 0; j < merged.getCount(); j++)
        {
            if (!matches.push(merged[j]))
            {
                success = false;
                break;
            }
        }
    }

    //clear  results if any push failed because half of it would be correct half not
    if (!success)
    {
        while (!matches.empty())
        {
            matches.pop();
        }
    }

    return success;
}

//the same index in each array refers to the same live file
inline void search(const string& input, const BPlusTree<>& tree, const DynamicArray<int>& fileIds, const DynamicArray<string>& fileNames,
    const DynamicArray<Document*>& documents, const DynamicArray<const BloomFilter*>& headFilters)
{
    string term;
    bool isPrefix = false;
    int length = int(input.size());

    if (input.empty())
    {
        cout << "error: search takes one word or a prefix ending in *" << endl;
        return;
    }

    for (int i = 0; i < length; i++)
    {
        char ch = input[i];

        if (ch == '*')
        {
            //the star needs a word before it and must be last
            if (term.empty() || i != length - 1)
            {
                cout << "error: search takes one word or a prefix ending in *" << endl;
                return;
            }

            isPrefix = true;
            break;
        }

        if (ch >= 'A' && ch <= 'Z')
        {
            ch += 'a' - 'A';
        }

        if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))
        {
            term += ch;
        }
        else
        {
            cout << "error: search takes one word or a prefix ending in *" << endl;
            return;
        }
    }

    int fileCount = fileIds.getCount();
    if (fileNames.getCount() != fileCount || documents.getCount() != fileCount || headFilters.getCount() != fileCount)
    {
        cout << "error: search failed" << endl;
        return;
    }

    //map each eligible fileid to its index in the arrays
    HashMap<int, int> eligible;
    for (int i = 0; i < fileCount; i++)
    {
        if (isPrefix)
        {
            eligible.insert(fileIds[i], i);
        }
        else if (headFilters[i] != nullptr && headFilters[i]->might_contain(term))
        {
            eligible.insert(fileIds[i], i);
        }
    }

    if (eligible.getCount() == 0)
    {
        cout << "no matches" << endl;
        return;
    }

    DynamicArray<SearchPosting> prefixMatches;
    const DynamicArray<SearchPosting>* postings;

    if (isPrefix)
    {
        if (!collect_prefix(tree, term, prefixMatches))
        {
            cout << "error: search failed" << endl;


            return;

        }
        postings = &prefixMatches;
    }
    else
    {
        postings = tree.find_postings(term);
    }

    if (postings == nullptr)
    {
        cout << "no matches" << endl;
        return;
    }

    int matchCount = 0;
    int documentCount = 0;
    int lastFileId = 0;

    for (int i = 0; i < postings->getCount(); i++)
    {
        const SearchPosting& posting = (*postings)[i];
        const int* fileIndex = eligible.find(posting.fileId);

        if (fileIndex == nullptr || posting.lineId <= 0 ||
            posting.lineId > 2147483647LL)
        {
            continue;
        }

        Document* document = documents[*fileIndex];
        if (document == nullptr)
        {
            continue;
        }

        const LineNode* line = document->findLine(int(posting.lineId));
        if (line == nullptr)
        {
            continue;
        }

        //find the current line number using the avl subtree sizes
        int lineNumber = 1;
        if (line->left != nullptr)
        {
            lineNumber += line->left->subTreeSize;
        }

        const LineNode* node = line;
        while (node->parent != nullptr)
        {
            const LineNode* parent = node->parent;

            if (node == parent->right)
            {
                lineNumber++;
                if (parent->left != nullptr)
                {
                    lineNumber += parent->left->subTreeSize;
                }
            }

            node = parent;
        }

        cout << fileNames[*fileIndex] << ":" << lineNumber
             << " [" << line->author << "] " << line->text << endl;

        matchCount++;
        if (posting.fileId != lastFileId)
        {
            documentCount++;
            lastFileId = posting.fileId;
        }
    }

    if (matchCount == 0)
    {
        cout << "no matches" << endl;
        return;
    }

    cout << matchCount << " match";
    if (matchCount != 1)
    {
        cout << "es";
    }

    cout << " in " << documentCount << " document";
    if (documentCount != 1)
    {
        cout << "s";
    }

    if (isPrefix)
    {
        cout << " (bloom: skipped for prefix queries)" << endl;
    }
    else
    {
        cout << " (bloom: " << eligible.getCount() << " of "  << fileCount << " documents passed)" << endl;
    }
}



//save the words since removing a posting can delete an entry
inline bool collect_index_words(const BPlusTree<>& tree,
    DynamicArray<string>& words)
{
    DynamicArray<const BPlusEntry*> entries;
    if (!tree.scan_prefix("", entries))
    {
        return false;
    }

    for (int i = 0; i < entries.getCount(); i++)
    {
        if (!words.push(entries[i]->token))
        {
            return false;
        }
    }

    return true;
}

//find the first lineid for this file after the one we already handled
inline bool find_next_line_id(const BPlusTree<>& tree, const string& word,
    int fileId, long long afterLineId, long long& lineId)
{
    const DynamicArray<SearchPosting>* postings = tree.find_postings(word);
    if (postings == nullptr)
    {
        return false;
    }

    SearchPosting from{ fileId, afterLineId };
    int position = BPlusTree<>::posting_index(*postings, from);

    if (position < postings->getCount() && (*postings)[position] == from)
    {
        position++;
    }

    if (position == postings->getCount() || (*postings)[position].fileId != fileId)
    {
        return false;
    }

    lineId = (*postings)[position].lineId;
    return true;
}

//for each word keep removing the first posting belonging to this file
inline bool remove_matching_postings(BPlusTree<>& tree, int fileId, const DynamicArray<string>& words)
{
    for (int i = 0; i < words.getCount(); i++)
    {
        long long lineId;
        while (find_next_line_id(tree, words[i], fileId, 0, lineId))
        {
            if (!tree.remove_posting(words[i], { fileId, lineId }))
            {
                return false;
            }
        }
    }

    return true;
}

inline bool remove_file_postings(BPlusTree<>& tree, int fileId)
{
    if (fileId <= 0)
    {
        return false;
    }

    DynamicArray<string> words;
    if (!collect_index_words(tree, words))
    {
        return false;
    }

    return remove_matching_postings(tree, fileId, words);
}

inline bool copy_file_postings(BPlusTree<>& tree, int sourceId, int newId)
{
    if (sourceId <= 0 || newId <= 0 || sourceId == newId)
    {
        return false;
    }

    DynamicArray<string> words;
    if (!collect_index_words(tree, words))
    {
        return false;
    }

    //check the new fileid has no postings before we start copying
    for (int i = 0; i < words.getCount(); i++)
    {
        long long existingLineId;
        if (find_next_line_id(tree, words[i], newId, 0, existingLineId))
        {
            return false;
        }
    }

    for (int i = 0; i < words.getCount(); i++)
    {
        long long lastLineId = 0;
        long long nextLineId;

        while (find_next_line_id(tree, words[i], sourceId, lastLineId, nextLineId))
        {
            if (!tree.add_posting(words[i], { newId, nextLineId }))
            {
                //everything under the new fileid came from this copy
                remove_matching_postings(tree, newId, words);
                return false;
            }

            lastLineId = nextLineId;
        }
    }

    return true;
}
