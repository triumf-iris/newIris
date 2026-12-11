#ifndef S3DETECTOR_H
#define S3DETECTOR_H

#include "IrisDetector.h"
#include <vector>

class S3Detector : public IrisDetector<S3Detector>
{
    friend class IrisDetector<S3Detector>;
protected:
    inline static std::vector<DetMat> frontDeadLayer = {
        {{IrisMaterial::Al, 13. / 27.}, 1.5 * 2.702 * 0.1},
        {{IrisMaterial::SiO2, 30. / 60.}, 3.5 * 2.32 * 0.1},
        {{IrisMaterial::Al, 13. / 27.}, 0.3 * 2.702 * 0.1},
        {{IrisMaterial::B, 5. / 10.}, 0.5 * 2.3502 * 0.1}};

    inline static std::vector<DetMat> backDeadLayer = {
        {{IrisMaterial::P, 15. / 31.}, 0.5 * 1.8219 * 0.1},
        {{IrisMaterial::Al, 13. / 27.}, 0.3 * 2.702 * 0.1}};

    inline static DetMat mainLayer = {{IrisMaterial::Si, 14. / 28.}, 100 * 2.3212 * .1};
    inline static std::pair<IrisMaterial, double> mainMaterial = {IrisMaterial::Si, 14. / 28.};
};

#endif
