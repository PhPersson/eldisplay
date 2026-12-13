#include "app_state.h"

String priceArea = "SE4";
bool addTax = false;
float threshold = 1.0f;
float currentPrice = 0.0f;
float upcomingPrice1 = NAN;
float upcomingPrice2 = NAN;
int priceStepSeconds = 900;
volatile bool restartRequested = false;