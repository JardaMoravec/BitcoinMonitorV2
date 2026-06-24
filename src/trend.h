#ifndef TREND_H
#define TREND_H

#include <Arduino.h>

enum Trend { TREND_NONE, TREND_UP, TREND_DOWN, TREND_FLAT };

class ValueHistory {
  public:
    ValueHistory();
    void push(float value);
    Trend getTrend(float current) const;

  private:
    static const int SIZE = 5;
    float _values[SIZE];
    int _count;
};

#endif
