#include "app_state.h"

String priceArea = "SE4";
bool addTax = false;
float threshold = 1.0f;
DisplayMode displayMode = DisplayMode::Default;
Language language = Language::Swedish;
DisplayOrientation displayOrientation = DisplayOrientation::Deg0;

float currentPrice = 0.0f;
float upcomingPrice1 = NAN;
float upcomingPrice2 = NAN;
float upcomingAvg4 = NAN;
int priceStepSeconds = 900;
volatile bool restartRequested = false;