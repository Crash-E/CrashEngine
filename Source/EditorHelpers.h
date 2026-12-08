#pragma once

#include "Globals.h"
#include <algorithm>
#include <cstdarg>



inline bool beginSettings(const char* id)
{
	if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingStretchProp))
		return false;
	ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthFixed, 140.0f);
	ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch);
	return true;
}

inline void settingLabel(const char* label)
{
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex(0);
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(label);
	ImGui::TableSetColumnIndex(1);
	ImGui::SetNextItemWidth(-FLT_MIN);
}

inline void settingText(const char* label, const char* format, ...)
{
	settingLabel(label);
	va_list args;
	va_start(args, format);
	ImGui::TextV(format, args);
	va_end(args);
}

inline bool settingFloat(const char* label, float& value, float step, float min, float max, const char* format = "%.2f")
{
	settingLabel(label);
	ImGui::PushID(label);
	bool changed = ImGui::InputFloat("##value", &value, step, step * 10.0f, format);
	ImGui::PopID();
	if (changed)
		value = std::clamp(value, min, max);
	return changed;
}

inline bool settingBool(const char* label, bool& value)
{
	settingLabel(label);
	ImGui::PushID(label);
	bool changed = ImGui::Checkbox("##value", &value);
	ImGui::PopID();
	return changed;
}

inline bool settingVector3(const char* label, Vector3& value, const char* format = "%.2f")
{
	settingLabel(label);
	ImGui::PushID(label);
	bool changed = ImGui::InputFloat3("##value", &value.x, format);
	ImGui::PopID();
	return changed;
}