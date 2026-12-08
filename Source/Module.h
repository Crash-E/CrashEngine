#pragma once

#include "Globals.h"
#include "EditorHelpers.h"

class Module
{
public:

	Module()
	{
	}

    virtual ~Module()
    {

    }

	virtual bool init() 
	{
		return true; 
	}

	virtual void update(double dt)
	{
	}

    virtual void preRender()
    {
    }

    virtual void postRender()
	{
	}

    virtual void render()
    {
    }

    virtual bool cleanUp()
	{ 
		return true; 
	}

	virtual const char* getName() const { return nullptr; }
	virtual bool isEditorOpenByDefault() const { return false; }
	virtual void drawEditor() {}
};
