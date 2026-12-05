#pragma once

#include "Module.h"

class NameModule : public Module
{
public:
	NameModule();
	~NameModule();

	bool init() override;

private:

};