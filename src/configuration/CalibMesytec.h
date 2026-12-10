// CalibMesytec.h

#ifndef CalibMesytec_H
#define CalibMesytec_H
#include <string>
#include <array>
#include <vector>

// Extern
// extern int gMesytecnitems;
class CalibMesytec
{
public:
	CalibMesytec();
	virtual ~CalibMesytec() {} //!

	std::string installPath;
	std::string fileGeometry;
	std::string fileELoss;
	std::string fileIC;
	std::string fileTr;
	std::string fileCsI1;
	std::string fileCsI2;
	std::string fileSd1r;
	std::string fileSd1s;
	std::string fileSd2r;
	std::string fileSd2s;
	std::string fileSur;
	std::string fileSus;
	std::string fileYd;
	std::string fileYu;
	std::string fileZdx;
	std::string fileZdy;
	std::string fileTCorrIC;
	std::string fileTCorrSi;

	bool boolGeometry;
	bool boolELoss;
	bool boolIC;
	bool boolTr;
	bool boolCsI1;
	bool boolCsI2;
	bool boolSd1r;
	bool boolSd1s;
	bool boolSd2r;
	bool boolSd2s;
	bool boolSur;
	bool boolSus;
	bool boolYd;
	bool boolYu;
	bool boolZdx;
	bool boolZdy;
	bool boolTCorrIC;
	bool boolTCorrSi;

	bool isLoaded = false;

	virtual void ReadFilenames(char *line);
	virtual void Load(std::string filename);
	virtual void Print();
	virtual void Clear();

	int CalibrateCsI1(std::vector<std::vector<double>> &offset, std::vector<std::vector<double>> &gain);
	int CalibrateCsI2(std::vector<std::vector<double>> &offset, std::vector<std::vector<double>> &gain);
	int CalibrateSd1r(std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateSd1s(std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateSd2r(std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateSd2s(std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateSur(std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateSus(std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateYd(std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateYu(std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateZdx(std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateZdy(std::vector<float> &offset, std::vector<float> &gain);

private:
	int CalibrateDetector(std::string file, bool boolDet, std::vector<float> &offset, std::vector<float> &gain);
	int CalibrateDetector(std::string file, bool boolDet, std::vector<std::vector<double>> &offset, std::vector<std::vector<double>> &gain);

};

#endif
// end
