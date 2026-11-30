#pragma once
#include <iostream>
#include "DataStructures.h"
#include "Document.h"
#include "fivePointTwo.h"
//#include "FivePointFive.h"
#include "fivepointsixMERGE.h"
#include "Commit(5,5).h"
using namespace std;
//here we go
bool mergeChecks(Node* inc, Node* target,const string& inName,const string& tgtName, CommitGraph& graph, CommonResult& result)
{
	if (inc == NULL) //1
	{
		cout << "error: " << inName << " does not exist" << endl;
		return false;
	}
	if (inc->isFolder == true)
	{
		cout << "error: " << inName << " is a folder, not a document" << endl;
		return false;
	}
	if (target == NULL)
	{
		cout << "error: " << tgtName << " does not exist" << endl;
		return false;
	}
	if (target->isFolder == true)
	{
		cout << "error: " << tgtName << " is a folder, not a document" << endl;
		return false;
	}
	//2
	if (inc == target)
	{
		cout << "error: a document cannot be merged into itself" << endl;
		return false;
	}
	//3
	if (inc->doc->getOperations().getCount() > 0)
	{
		cout << "error: " << inc->name << " has staged changes; save or discard first" << endl;
		return false;
	}
	if (target->doc->getOperations().getCount() > 0)
	{
		cout << "error: " << target->name << " has staged changes; save or discard first" << endl;
		return false;

	}
	//4
	graph.findCommon(target->head, inc->head, result);
	if (result.ancestor == NULL)
	{
		cout << "error: " << target->name << " and " << inc->name << " share no common ancestor" << endl;
		return false;
	}
	if (result.ancestor == inc->head)
	{
		cout << "already up to date" << endl;
		return false;

	}
	return true;
}

//push newest git first
void collectInc(Node* inc, CommonResult& res, Stack<Commit*>& incStack)
{
	HashMap<int, bool> onlyInc;
	for (int i = 0;i < res.secondAhead.getCount();++i)
	{
		onlyInc.insert(res.secondAhead[i], true);
	}
	Commit* temp = inc->head;
	while (temp != NULL && onlyInc.find(temp->id) != NULL)
	{
		incStack.push(temp);
		temp = temp->parent1; //1st parent
	}
}