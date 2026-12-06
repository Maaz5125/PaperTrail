#pragma once
#include <iostream>
#include <string>
#include "DataStructures.h"
#include "Document.h"
#include "5.7.h"
#include "SihMihLarihTih.h"
using namespace std;
void getPositions(const string& w, int m, int k, DynamicArray<int>& out)
{
	while (out.empty() != true)
	{
		out.pop();
	}
	unsigned long long h1 = 0;
	unsigned long long h2 = 0;
	getBloomHashes(w, h1, h2);
	for (unsigned long long i = 0;i < k;++i)
	{
		int pos = (h1 + i * h2) % m;
		out.push(pos);
	}
}

class counterBloom
{
	int m;//counters
	int k;//positions
	unsigned char* counters;
	DynamicArray<int> spots;//reused for pos

	// Even positions use the low four bits and odd positions use the high four.
	int getCounter(int position) const
	{
		int shift = (position % 2) * 4;
		return (counters[position / 2] >> shift) & 15;
	}

	void setCounter(int position, int value)
	{
		int shift = (position % 2) * 4;
		int mask = 15 << shift;
		unsigned char& packed = counters[position / 2];
		packed = static_cast<unsigned char>((packed & ~mask) | (value << shift));
	}

public:
	counterBloom(int size = 1024, int hashes = 3)
	{
		m = size;
		k = hashes;
		counters = new unsigned char[m / 2 + m % 2]{};
	}
	~counterBloom()
	{
		delete[] counters;
	}
	void add(const string& word)
	{
		getPositions(word, m, k, spots);
		for (int i = 0;i < spots.getCount();++i)
		{
			int position = spots[i];
			int value = getCounter(position);
			if (value < 15)
			{
				setCounter(position, value + 1);
			}
		}
	}
	void remove(const string& w)
	{
		getPositions(w, m, k, spots);
		for (int i = 0;i < spots.getCount();++i)
		{
			int position = spots[i];
			int value = getCounter(position);
			if (value > 0 && value < 15)
			{
				setCounter(position, value - 1);
			}
		}
	}
	bool mightHave(const string& w)
	{
		getPositions(w, m, k, spots);
		for (int i = 0;i < spots.getCount();++i)
		{
			if (getCounter(spots[i]) == 0)
			{
				return false;
			}
		}
		return true;
	}
	//for the 5.12 checker, biggest counter in the filter
	int maxCounter() const
	{
		int biggest = 0;
		for (int i = 0;i < m;++i)
		{
			int value = getCounter(i);
			if (value > biggest)
			{
				biggest = value;
			}
		}
		return biggest;
	}
	int saturated() const
	{
		int total = 0;
		for (int i = 0;i < m;++i)
		{
			if (getCounter(i) == 15)
			{
				++total;
			}
		}
		return total;
	}
};
bool isWordChar(const string& word)
{
	if (word.empty() == true)
	{
		return false;
	}
	for (int i = 0;i < word.size();++i)
	{
		char w = word[i];
		bool smol = (w >= 'a' && w <= 'z');
		bool big = (w >= 'A' && w <= 'Z');
		bool dig = (w >= '0' && w <= '9');
		if (smol == false && big == false && dig == false)
		{
			return false;
		}
	}
	return true;
}
//exp only for 1 char :( 
string lowerWord(const string& word)
{
	string s = word;
	for (int i = 0;i < word.size();++i)
	{
		if (s[i] >= 'A' && s[i] <= 'Z')
		{
			s[i] = s[i] - 'A' + 'a';
		}
	}
	return s;
}

class blockList
{
	counterBloom filter;
	HashMap<string, bool> exact;
	DynamicArray<string> wor;
	int avoided = 0;
public:
	blockList(int m = 1024, int k = 3) : filter(m,k) {}
	
	void block(const string & word)	
	{
		if (isWordChar(word) == false) 
		{
			cout << "error: a blocked word may contain only letters and digits" << endl;
			return;
		}
		string low = lowerWord(word);
		if (exact.find(low) != NULL)
		{
			cout << "error: " << low << " is already blocked" << endl;
			return;
		}
		exact.insert(low, true);
		wor.push(low);
		filter.add(low);
		cout << "blocked " << low << endl;
	}
	void unblock(const string& word)
	{
		string low = lowerWord(word);
		if (exact.find(low) == nullptr) 
		{
			cout << "error: " << low << " is not blocked" << endl;
			return;
		}
		exact.remove(low);
		for (int i = 0; i < wor.getCount(); ++i) {
			if (wor[i] == low) {
				wor.removeAT(i);
				break;
			}
		}
		filter.remove(low);
		cout << "unblocked " << low << endl;
	}
	bool isBlocked(const string& token,bool count = true) 
	{
		if (filter.mightHave(token) == false)
		{
			if (count == true)
			{
			++avoided;
		    }
			return false;
		}
		return exact.find(token) != nullptr;
	}

	//for the 5.12 checker
	bool inExactSet(const string& w)
	{
		return exact.find(w) != nullptr;
	}
	bool countersAboveZero(const string& w)
	{
		return filter.mightHave(w);//mightHave is false if any of the k counters is 0
	}
	int maxCounter() const
	{
		return filter.maxCounter();
	}
	int getAvoided() const 
	{
		return avoided;
	}

	const DynamicArray<string>& getWords() const 
	{
		return wor;
	}
	void printBlocked()
	{
		DynamicArray<string> sorted;
		for (int i = 0; i < wor.getCount(); i++)
		{
			sorted.push(wor[i]);
		}
		for (int i = 0; i < sorted.getCount() - 1; ++i)
		{
			bool swapped = false;
			for (int j = 0; j < sorted.getCount() - 1 - i; ++j)
			{
				if (sorted[j] > sorted[j + 1])
				{
					string temp = sorted[j];
					sorted[j] = sorted[j + 1];
					sorted[j + 1] = temp;
					swapped = true;
				}
			}
			if (swapped == false)
			{
				break;//no swaps means already sorted
			}
		}
		for (int i = 0; i < sorted.getCount(); i++) 
		{
			cout << sorted[i] << endl;
		}
		cout << "exact lookups avoided: " << avoided << endl;
	}
	void checkLine(int n, const string& txt)
	{
		WordBuffer buf;
		buf.processSentence(txt);
		for (int i = 0; i < buf.getWordCount(); i++)
		{
			if (isBlocked(buf.getWord(i)) == true)
			{
				cout << "warning: line " << n << " contains blocked word \"" << buf.getWord(i) << "\"" << endl;
			}
		}
	}
	int blockedCount(const Document& doc)//lines with at least one blocked word
	{
		int total = 0;
		WordBuffer buf;
		for (int line = 1; line <= doc.getLineCount(); line++)
		{
			buf.processSentence(doc.getLine(line)->text);
			for (int i = 0; i < buf.getWordCount(); i++)
			{
				if (isBlocked(buf.getWord(i), false))
				{
					++total;
					break;
				}
			}
		}
		return total;
	}

};

