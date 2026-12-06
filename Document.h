#pragma once
#include <string>
#include <iostream>
using namespace std;
#include "DataStructures.h"

struct LineNode
{
	long long int lineId;
	LineNode* left;
	LineNode* right;
	LineNode* parent;
	int height;
	int subTreeSize;
	string text;
	string author;
	LineNode(long long int id = 0, const string& lineText = "", const string& lineAuthor = "") : text(lineText), author(lineAuthor)
	{
		left = right = parent = nullptr;
		height = 1;
		subTreeSize = 1;
		lineId = id;
	}

};
struct LineOperation
{
	string type;
	string oldText;
	string newText;
	string oldAuthor;
	string newAuthor;
	int lineId = 0;
	int anchorLineId = 0;
	int prevLineId = 0;
};
class AVLTree
{
private:
	LineNode* root;

	int height(const LineNode* node) const
	{
		return node ? node->height : 0;
	}

	int getBalanceFactor(const LineNode* node) const
	{
		return height(node->left) - height(node->right);
	}

	void rebalance(LineNode* node)
	{
		while (node != nullptr)
		{
			
			updateNode(node);
			
			int balance = getBalanceFactor(node);
			if (balance > 1)
			{
				if (getBalanceFactor(node->left) < 0)
				{
					
					leftRotate(node->left);
				}
				node = rightRotate(node);
			}
			else if (balance < -1)
			{
				if (getBalanceFactor(node->right) > 0)
				{
					
					rightRotate(node->right);
				}
				node = leftRotate(node);
			}
			node = node->parent;
		
		}
	}

	LineNode* findLeftMost(LineNode* node)
	{
		while (node->left != nullptr)
		{
			node = node->left;
		}
		return node;
	}

	void clear(LineNode* node)
	{
		if (node == nullptr)
		{
			return;
		}

		clear(node->left);
		clear(node->right);
		delete node;
	}

public:
	AVLTree()
	{
		root = nullptr;
	}

	~AVLTree()
	{
		clear(root);
	}

	LineNode* getRoot() const
	{
		return root;
	}

	void updateNode(LineNode* node)
	{
		int leftHeight = height(node->left);
		int rightHeight = height(node->right);
		int leftSize;
		int rightSize;

		if (node->left != nullptr)
		{
			leftSize = node->left->subTreeSize;
		}
		else
		{
			leftSize = 0;

		}

		if (node->right != nullptr)
		{
			rightSize = node->right->subTreeSize;
		}
		else
		{
			rightSize = 0;

		}
		node->height = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
		node->subTreeSize = 1 + leftSize + rightSize;
	}

	LineNode* insert(LineNode* anchor, long long int lineId, const string& text, const string& author)
	{
		LineNode* node = new LineNode(lineId, text, author);
		if (root == nullptr)
		{
			root = node;
			return node;
		}
		/*
		
		Insert after a node, with a double rotation. There are no keys to compare: insert 2 puts the new line right after line 1. If
		the anchor has no right child the new node becomes its right child; otherwise it becomes the left child of the leftmost node in
		the anchor’s right subtree (the anchor’s in-order successor). Then walk up, update heights and sizes, and rebalance.
		
		following above logic fire emoji
		*/
		if (anchor == nullptr)
		{
			LineNode* first = findLeftMost(root);
			first->left = node;
			
			
			node->parent = first;
		}
		else if (anchor->right == nullptr)
		{
			
			anchor->right = node;
			node->parent = anchor;
		}
		
		
		else
		{
			
			LineNode* next = findLeftMost(anchor->right);
			next->left = node;
			node->parent = next;
		}

		rebalance(node->parent);
		return node;
	}

	bool erase(LineNode* node)
	{
		if (node == nullptr)
		{
			return false;
		}

		LineNode* parent = node->parent;
		LineNode* start = parent;
		LineNode* replacement;
		if (node->left == nullptr)
		{
			replacement = node->right;
		}
		else if (node->right == nullptr)
		{
			replacement = node->left;
		}
		else
		{	
			LineNode* successor = findLeftMost(node->right);
			if (successor->parent != node)
			{
				start = successor->parent;
				start->left = successor->right;
				if (start->left != nullptr)
				{
					start->left->parent = start;
				}
				successor->right = node->right;
				successor->right->parent = successor;
			}
			else
			{
				start = successor;
			}

			successor->left = node->left;
			successor->left->parent = successor;
			replacement = successor;
		}

		if (parent == nullptr)
		{
			root = replacement;
		}
		else if (parent->left == node)
		{
			parent->left = replacement;
		}
		else
		{
			parent->right = replacement;
		}

		if (replacement != nullptr)
		{
			replacement->parent = parent;
		}

		delete node;
		rebalance(start);
		return true;
	}

	LineNode* select(int lineNumber) const //givs the node at line nukber
	{
		LineNode* node = root;

		while (node != nullptr)
		{
	
			int position;
			if (node->left != nullptr)
			{
				position = node->left->subTreeSize + 1;
			}
			else
			{
				position = 1;
			}

			if (lineNumber == position)
			{
				//we found it 
				return node;
			}
			else if (lineNumber < position)
			{
				node = node->left;
			}
			else
			{
				//skip the left subtree and this node and  then goes right.
				lineNumber = lineNumber - position;
				node = node->right;
			}
		}
	

		return nullptr;
	}

	int rank(const LineNode* node) const//number line of a node
	{
		if (node == nullptr)
		{
			return 0;
		}

		int lineNumber = 1;

		if (node->left != nullptr)
		{
			lineNumber += node->left->subTreeSize;

		}
		while (node->parent != nullptr)
		{
			const LineNode* parent = node->parent;
			if (parent->right == node)
			{

				if (parent->left != nullptr)
				{
					lineNumber += 1 + parent->left->subTreeSize;
				}
				else
				{
					lineNumber += 1;
				}
			}
			node = parent;
		}
		return lineNumber;
	}

	LineNode* rightRotate(LineNode* node)
	{
		LineNode* newTop = node->left;
		LineNode* moved = newTop->right;

		LineNode* parent = node->parent;
		newTop->parent = parent;
		if (parent == nullptr)
		{
			root = newTop;
		}
		else if (parent->left == node)
		{
			parent->left = newTop;
		}
		else
		{
			parent->right = newTop;
		}

		newTop->right = node;
		node->parent = newTop;
		node->left = moved;
		if (moved != nullptr)
		{
			moved->parent = node;
		}

		updateNode(node);
		updateNode(newTop);
		return newTop;
	}

	LineNode* leftRotate(LineNode* node)
	{
		LineNode* newTop = node->right;
		LineNode* moved = newTop->left;

		LineNode* parent = node->parent;
		newTop->parent = parent;
		if (parent == nullptr)
		{
			root = newTop;
		}
		else if (parent->left == node)
		{
			parent->left = newTop;
		}
		else
		{
			parent->right = newTop;
		}

		newTop->left = node;
		node->parent = newTop;
		node->right = moved;
		if (moved != nullptr)
		{
			moved->parent = node;
		}

		updateNode(node);
		updateNode(newTop);
		return newTop;
	}
};

inline int lineCounter = 0;

class Document
{
private:	
	AVLTree tree;
	CircularQueue<LineOperation> operations;
	HashMap<int, LineNode*> hmap;
	//key  is the value we search for in the value (key is inside value)
public:

	Document()
	{
		
	}

	LineNode* findLine(int id)
	{
		LineNode** temp = hmap.find(id);//this will return the pointer to the node containg that id and we js return that
		if (temp != nullptr)
		{
			return *temp;
		}
		else return nullptr;
	}

	bool insertLine(int newLineId, int anchorLineId, string text, string author)
	{
		if (newLineId <= 0)
		{
			return false;
		}

		if (findLine(newLineId) != nullptr)//new line shoild not previously exist
		{
			return false;
		}

		bool top = false;

		if (anchorLineId == 0)
		{
			top = true;

		}

		LineNode* temp = nullptr;
		if (top == false)
		{
			temp = findLine(anchorLineId);
			if (temp == nullptr)
			{
				return false;
			}
		}


		LineNode* node = tree.insert(temp, newLineId, text, author);
		if (hmap.insert(newLineId, node) == false)
		{
			tree.erase(node);
			return false;
			///since the node didnt isnert in hmap, we also remove from tree
		}
		return true;
	}

	bool deleteLine(int LineId, int prevLineId, string oldText, string oldAuthor)
	{
		if (LineId <= 0)
		{
			return false;
		}

		LineNode* node = findLine(LineId);
		if (node == nullptr)
		{
			return false;
		}
		

		hmap.remove(LineId);
		return tree.erase(node);
	}

	bool editLine(int LineId, string oldText, string newText, string oldAuthor, string author)
	{
		if (LineId <= 0)
		{
			return false;
		}

		LineNode* node = findLine(LineId);
		if (node == nullptr)
		{
			return false;
		}

		node->author = author;
		node->text = newText;

		return true;
	}
	void print(LineNode* node)
	{
		if (node == nullptr)
		{
			return;
		}
		print(node->left);

		cout << tree.rank(node) << " [" << node->author << "] " << node->text << endl;
		print(node->right);
	}

	void print()
	{
		print(tree.getRoot());
	}

	int getLineCount() const
	{
		const LineNode* root = tree.getRoot();
		return root != nullptr ? root->subTreeSize : 0;
	}

	LineNode* getLine(int lineNumber) const
	{
		return tree.select(lineNumber);
	}

	void countAuthors(LineNode* node, DynamicArray<string>& authorNames, DynamicArray<int>& authorLineCount)
	{
		if (node == nullptr)
		{
			return;
		}

		countAuthors(node->left, authorNames, authorLineCount);



		bool found = false;

		for (int i = 0; i < authorNames.getCount(); i++)
		{
			if (authorNames[i] == node->author)
			{
				authorLineCount[i]++;
				found = true;
				break;
			}
		}

		if (!found)
		{
			authorNames.push(node->author);
			authorLineCount.push(1);
		}


		countAuthors(node->right, authorNames, authorLineCount);
	}

	void authors()
	{
		DynamicArray<string> authorNames;
		DynamicArray<int> authorLineCount;

		countAuthors(tree.getRoot(), authorNames, authorLineCount);

		for (int i = 0; i < authorNames.getCount(); i++)
		{
			cout << authorNames[i] << " " << authorLineCount[i];

			if (authorLineCount[i] == 1)
			{
				cout << " line" << endl;
			}
			else
			{
				cout << " lines" << endl;
			}
		}
	}

	bool stageInsert(int lineNumber, string text, string author)
	{
		if (lineNumber <= 0) return false;
		LineNode* node = tree.getRoot();
		int lineCount = 0;
		if (node != nullptr)
		{
			lineCount = node->subTreeSize;
		}

		if (lineNumber > lineCount + 1 || lineCount >= 5000)
		{
			return false;

		}

		//now finding the id of the line above the one to be added
		int newId = 0;
		if (lineNumber > 1)
		{
			LineNode* temp = tree.select(lineNumber - 1);
			newId = temp->lineId;
		}

		LineOperation op;
		op.anchorLineId = newId;
		op.lineId = lineCounter + 1;
		op.newAuthor = author;
		op.newText = text;
		op.type = "insert";

		if (this->insertLine(op.lineId, newId, text, author) == false)//insert in the document
		{
			return false;

		}

		//now isnert in operations queueu
		if (operations.push(op) == false)
		{
			deleteLine(op.lineId, op.anchorLineId, text, author);
			return false;
		}

		lineCounter = op.lineId;
		return true;
	}


	bool stageEdit(int lineNumber, string newText, string author)
	{
		
		LineNode* node = tree.select(lineNumber);
		if (node == nullptr)
		{
			return false;
		}

		
		LineOperation op;
		op.lineId = (node->lineId);
		op.oldText = node->text;
		op.newText = newText;
		op.newAuthor = author;
		op.oldAuthor = node->author;
		op.type = "edit";

		//now editing the document
		if (!editLine(op.lineId, op.oldText, op.newText, op.oldAuthor, op.newAuthor))
		{
			return false;
		}

		//now store the edit and if it fails then revert those changes
		if (!operations.push(op))
		{
			editLine(op.lineId, op.newText, op.oldText, op.newAuthor, op.oldAuthor);
			return false;
		}

		return true;
	}
	bool stageDelete(int lineNumber)
	{
		LineNode* node = tree.select(lineNumber);
		if (node == nullptr)
		{
			return false;
		}

		bool isFirstLine = (lineNumber == 1);

		LineOperation op;
		op.lineId = static_cast<int>(node->lineId);
		op.oldText = node->text;
		op.oldAuthor = node->author;
		op.type = "delete";


		if (isFirstLine)
		{
			op.prevLineId = 0;
		}
		else
		{
			LineNode* previous = tree.select(lineNumber - 1);
			op.prevLineId = previous->lineId;
		}

		if (!deleteLine(op.lineId, op.prevLineId, op.oldText, op.oldAuthor))
		{
			
			return false;
		}


		//record the deletion and if it fails then revert the changes
		if (!operations.push(op))
		{
			insertLine(op.lineId, op.prevLineId, op.oldText, op.oldAuthor);
			return false;
		}

		return true;
	}


	const CircularQueue<LineOperation>& getOperations() const
	{
		return operations;
	}

	//for the 5.12 checker
	LineNode* getRoot() const
	{
		return tree.getRoot();
	}

	int getMapCount() const
	{
		return hmap.getCount();
	}

	void clearOperations()
	{
		int size = operations.getCount();
		LineOperation dummy;

		for (int i = 0; i < size; i++)
		{
			operations.pop(dummy);
		}
	}

	bool discard()
	{
		if (operations.empty())
		{
			cout << "nothing to discard" << endl;
			return false;
		}

		int size = operations.getCount();

		for (int i = size - 1;i >= 0;i--)
		{
			LineOperation op = operations.get(i);
			bool done = false;

			if (op.type == "edit")
			{
				done = editLine(op.lineId, op.newText, op.oldText, op.newAuthor, op.oldAuthor);

			}

			else if (op.type == "insert")
			{
				done = deleteLine(op.lineId, op.anchorLineId, op.newText, op.newAuthor);

			}
			else if (op.type == "delete")
			{
				done = insertLine(op.lineId, op.prevLineId, op.oldText, op.oldAuthor);
			}

			if (done == false)
			{
				return false;
			}
		}

		LineOperation dummyval;
		for (int i = 0;i < size;i++)
		{
			operations.pop(dummyval);
		}

		cout << "discarded " << size << (size == 1 ? " staged op" : " staged ops") << endl;
		return true;
	}
};

