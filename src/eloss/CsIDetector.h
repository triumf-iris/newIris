#ifndef CSIDETECTOR_H
#define CSIDETECTOR_H

#include "IrisDetector.h"
#include <vector>

class CsIDetector : public IrisDetector<CsIDetector>
{
    friend class IrisDetector<CsIDetector>;
protected:
    inline static std::vector<DetMat> frontDeadLayer = {
        {{IrisMaterial::Mylar, 100. / 192.}, 6. * 1.4 * 0.1}};

    inline static std::vector<DetMat> backDeadLayer = {};

    inline static DetMat mainLayer = {{IrisMaterial::CsI, 108. / 260.}, 12000. * 4.51 * 0.1};
    inline static std::pair<IrisMaterial, double> mainMaterial = {IrisMaterial::CsI, 108. / 260.};
};

#endif
