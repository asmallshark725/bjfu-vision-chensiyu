#pragma once
#include "light.hpp"
#include <cmath>
// 由两根灯条建立的候选装甲板；是否接受该组合由 Detector 进一步筛选。
class Armor {
  private:
    Light left;
    Light right;

  public:
    Armor(const Light &first, const Light &second);
    double getCenterX() const;
    double getCenterY() const;
    bool isParallel(double maxAngleDiff) const;
};
