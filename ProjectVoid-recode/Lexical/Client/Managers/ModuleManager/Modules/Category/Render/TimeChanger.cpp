#include "TimeChanger.h"

TimeChanger::TimeChanger() : Module("TimeChanger", "change the time", Category::RENDER) {
	registerSetting(new SliderSetting<float>("Time", "NULL", &time, 0.f, 0.f, 1.f));
}