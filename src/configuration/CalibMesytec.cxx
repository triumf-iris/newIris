#include "CalibMesytec.h"
#include <stdio.h>
#include <stdlib.h>
#include <cstring>

CalibMesytec::CalibMesytec()
{
	CalibMesytec::Clear();
}

void CalibMesytec::ReadFilenames(char *line)
{
	bool expect_val = true;
	char *from = line;
	char *to = line;
	while (*from)
	{
		if (*from > 32)
		{
			*to = *from;
			to++;
		}
		from++;
	}
	*to = 0;
	if (*line == 0)
		return; // line is empty

	char *val = strchr(line, '=');
	if (!val)
	{
		val = strchr(line, '!');
		expect_val = false;
	}
	if (!val)
		printf("Missing = or ! in input file, line: '%s'\n", line);
	*val = 0;

	// trim param name
	char *trm = val - 1;
	while (*trm <= 32)
		*(trm--) = 0;

	val++;
	if (*val == 0 && expect_val)
		printf("Value missing for parameter %s\n", line);

	char cval[256];
	std::string strval;
	sscanf(val, "%s", cval);
	strval = cval;

	//	parameter of type string:
	if (strcmp(line, "PATH") == 0)
	{
		installPath = strval;
		fileGeometry = strval;
		fileELoss = strval;
		fileIC = strval;
		fileTr = strval;
		fileCsI1 = strval;
		fileCsI2 = strval;
		fileSd1r = strval;
		fileSd1s = strval;
		fileSd2r = strval;
		fileSd2s = strval;
		fileSur = strval;
		fileSus = strval;
		fileYd = strval;
		fileYu = strval;
		fileZdx = strval;
		fileZdy = strval;
		fileTCorrIC = strval;
		fileTCorrSi = strval;
	}
	if (strcmp(line, "GEOMETRY") == 0)
	{
		fileGeometry += strval;
		boolGeometry = true;
	}
	if (strcmp(line, "ELOSS") == 0)
	{
		fileELoss += strval;
		boolELoss = true;
	}
	if (strcmp(line, "IC") == 0)
	{
		fileIC += strval;
		boolIC = true;
	}
	if (strcmp(line, "TRIFIC") == 0)
	{
		fileTr += strval;
		boolTr = true;
	}
	if (strcmp(line, "CSI1") == 0)
	{
		fileCsI1 += strval;
		boolCsI1 = true;
	}
	if (strcmp(line, "CSI2") == 0)
	{
		fileCsI2 += strval;
		boolCsI2 = true;
	}
	if (strcmp(line, "SD1R") == 0)
	{
		fileSd1r += strval;
		boolSd1r = true;
	}
	if (strcmp(line, "SD1S") == 0)
	{
		fileSd1s += strval;
		boolSd1s = true;
	}
	if (strcmp(line, "SD2R") == 0)
	{
		fileSd2r += strval;
		boolSd2r = true;
	}
	if (strcmp(line, "SD2S") == 0)
	{
		fileSd2s += strval;
		boolSd2s = true;
	}
	if (strcmp(line, "SUR") == 0)
	{
		fileSur += strval;
		boolSur = true;
	}
	if (strcmp(line, "SUS") == 0)
	{
		fileSus += strval;
		boolSus = true;
	}
	if (strcmp(line, "YD") == 0)
	{
		fileYd += strval;
		boolYd = true;
	}
	if (strcmp(line, "YU") == 0)
	{
		fileYu += strval;
		boolYu = true;
	}
	if (strcmp(line, "ZDX") == 0)
	{
		fileZdx += strval;
		boolZdx = true;
	}
	if (strcmp(line, "ZDY") == 0)
	{
		fileZdy += strval;
		boolZdy = true;
	}
	if (strcmp(line, "TCORR_IC") == 0)
	{
		fileTCorrIC += strval;
		boolTCorrIC = true;
	}
	if (strcmp(line, "TCORR_SI") == 0)
	{
		fileTCorrSi += strval;
		boolTCorrSi = true;
	}
}

void CalibMesytec::Load(std::string filename)
{

	boolGeometry = false;
	boolELoss = false;
	boolIC = false;
	boolTr = false;
	boolCsI1 = false;
	boolCsI2 = false;
	boolSd1r = false;
	boolSd1s = false;
	boolSd2r = false;
	boolSd2s = false;
	boolSur = false;
	boolSus = false;
	boolYd = false;
	boolYu = false;
	boolZdx = false;
	boolZdy = false;
	boolTCorrIC = false;
	boolTCorrSi = false;

	char line[256];
	FILE *file = fopen(filename.data(), "rb");
	if (!file)
	{
		printf("CalibMesytec: Cannot open config file '%s' for reading. Stop.\n", filename.data());
		// exit(0);
	}
	else
	{
		printf("Reading config file '%s'\n", filename.data());

		while (!feof(file))
		{
			if (!fgets(line, 256, file))
				break;
			printf("%s", line);
			// skip leading white spaces
			char *ptr = line;
			while ((*ptr > 0) && (*ptr < 32))
				ptr++;
			// printf("%s\n",ptr[0]);
			switch (ptr[0])
			{
			case 0:
			case '#':
			case '/':
				continue;
			default:
				ReadFilenames(ptr);
			}
		}
		fclose(file);
		file = NULL;
	}
	isLoaded = true;
}

void CalibMesytec::Print()
{
	printf("\n********************************\n");
	printf("** Mesytec calibration files: **\n");
	if (boolGeometry)
		printf("Experiment geometry: %s\n", fileGeometry.data());
	else
		printf("No experiment geometry specified.\n");
	if (boolELoss)
		printf("Energy loss root file: %s\n", fileELoss.data());
	else
		printf("No energy loss root file specified.\n");
	if (boolIC)
		printf("Ionization chamber calibration: %s\n", fileIC.data());
	else
		printf("No ionization chamber calibration specified.\n");
	if (boolTr)
		printf("TRIFIC calibration: %s\n", fileTr.data());
	else
		printf("No TRIFIC calibration specified.\n");
	if (boolCsI1)
		printf("CsI1 calibration: %s\n", fileCsI1.data());
	else
		printf("No CsI1 calibration specified.\n");
	if (boolCsI2)
		printf("CsI2 calibration: %s\n", fileCsI2.data());
	else
		printf("No CsI2 calibration specified.\n");
	if (boolSd1r)
		printf("Sd1r calibration: %s\n", fileSd1r.data());
	else
		printf("No Sd1r calibration specified.\n");
	if (boolSd1s)
		printf("Sd1s calibration: %s\n", fileSd1s.data());
	else
		printf("No Sd1s calibration specified.\n");
	if (boolSd2r)
		printf("Sd2r calibration: %s\n", fileSd2r.data());
	else
		printf("No Sd2r calibration specified.\n");
	if (boolSd2s)
		printf("Sd2s calibration: %s\n", fileSd2s.data());
	else
		printf("No Sd2s calibration specified.\n");
	if (boolSur)
		printf("Sur calibration: %s\n", fileSur.data());
	else
		printf("No Sur calibration specified.\n");
	if (boolSus)
		printf("Sus calibration: %s\n", fileSus.data());
	else
		printf("No Sus calibration specified.\n");
	if (boolYd)
		printf("Yd calibration: %s\n", fileYd.data());
	else
		printf("No Yd calibration specified.\n");
	if (boolYu)
		printf("Yu calibration: %s\n", fileYu.data());
	else
		printf("No Yu calibration specified.\n");
	if (boolZdx)
		printf("Zdx calibration: %s\n", fileZdx.data());
	else
		printf("No Zdx calibration specified.\n");
	if (boolZdy)
		printf("Zdy calibration: %s\n", fileZdy.data());
	else
		printf("No Zdy calibration specified.\n");
	if (boolTCorrIC)
		printf("Time dependent IC correction: %s\n", fileTCorrIC.data());
	else
		printf("No time dependent IC correction specified.\n");
	if (boolTCorrSi)
		printf("Time dependent Si correction: %s\n", fileTCorrSi.data());
	else
		printf("No time dependent Si correction specified.\n");
	printf("********************************\n\n");
}
void CalibMesytec::Clear()
{
}

int CalibMesytec::CalibrateDetector(std::string file, bool boolDet, std::vector<float> &offset, std::vector<float> &gain)
{
	int Chan = -1;
	double a, b;

	//************** Calibrate IC, not yet implemented! *********************************
	FILE *pFile;
	char lineBuff[256];

	Chan = -1;

	if(!(offset.size() > 0) || offset.size() != gain.size())
	{
		printf("Vectors sizes not set correctly! Either zero or mismatch. \n");
		return -1; // Vectors improperly defined.
	}

	pFile = fopen(file.c_str(), "r");

	if (pFile == NULL || boolDet == false)
	{
		//fprintf(logFile, "No calibration file for Sd2 rings. Skipping Sd2r calibration.\n");
		//printf("No calibration file for Sd2 rings. Skipping Sd2r calibration.\n");
		for (size_t i = 0; i < offset.size(); i++)
		{
			offset[i] = 0.;
			gain[i] = 1.;
		}
		return 1; //No Calibration file. Skipping calibration.
	}
	else if (fgets(lineBuff, sizeof(lineBuff), pFile) != NULL)
	{
		printf("Reading config file '%s'\n", file.c_str());
		int baseChan = -1;
		for (size_t i = 0; i < offset.size(); i++)
		{
			if (fscanf(pFile, "%d%lf%lf", &Chan, &a, &b) == 3)
			{
				if(baseChan == -1)
					baseChan = Chan;
				offset[Chan - baseChan] = a;
				gain[Chan - baseChan] = b;
				printf("Offset/Pedestal %lf Gain %lf\n", offset[Chan - baseChan], gain[Chan - baseChan]);
			}
		}
		fclose(pFile);
		printf("\n");
		return 0; //Caibration successful
	}
	else
		return 2; //Calibration file exists but is empty. Skipping Calibration.
}

int CalibMesytec::CalibrateDetector(std::string file, bool boolDet, std::vector<std::vector<double>> &offset, std::vector<std::vector<double>> &gain)
{
	int Chan = -1;
	double a, b;
	int g; // for ringwise calibration of CsI

	//************** Calibrate IC, not yet implemented! *********************************
	FILE *pFile;
	char lineBuff[256];

	Chan = -1;

	if(!(offset.size() > 0) || offset.size() != gain.size() || offset[0].size() != gain[0].size())
	{
		printf("Vectors sizes not set correctly! Either zero or mismatch. \n");
		return -1; // Vectors improperly defined.
	}

	pFile = fopen(file.c_str(), "r");

	if (pFile == NULL || boolDet == false)
	{
		// perror ("No file");
		//fprintf(logFile, "No calibration file for CsI1. Skipping CsI1 calibration.\n");
		//printf("No calibration file for CsI1. Skipping CsI1 calibration.\n");
		for (size_t i = 0; i < offset.size(); i++)
		{
			for (size_t j = 0; j < offset[0].size(); j++)
			{
				gain[i][j] = 1.;
				offset[i][j] = 0.;
			} // for
		}
		return 1; //No Calibration file. Skipping calibration.
	}
	else if (fgets(lineBuff, sizeof(lineBuff), pFile) != NULL)
	{
		printf("Reading config file '%s'\n", file.c_str());
		int baseChan = -1;
		for (size_t i = 0; i < offset[0].size(); i++)
		{
			for (size_t j = 0; j < offset.size(); j++)
			{
				if (fscanf(pFile, "%d%d%lf%lf", &Chan, &g, &a, &b) == 4)
				{
					if(baseChan == -1)
						baseChan = Chan;
					offset[g][Chan - baseChan] = a;
					gain[g][Chan - baseChan] = b;
					printf("calibration par: adc =%d\tc=%d\tpeds=%f\tgain=%f\n", Chan, g, a, b);
				}
			} // for
		}
		fclose(pFile);
		printf("\n");
		return 0; //Caibration successful
	}
	else
		return 2; //Calibration file exists but is empty. Skipping Calibration.
}

int CalibMesytec::CalibrateCsI1(std::vector<std::vector<double>> &offset, std::vector<std::vector<double>> &gain)
{
	return CalibrateDetector(fileCsI1, boolCsI1, offset, gain);
}

int CalibMesytec::CalibrateCsI2(std::vector<std::vector<double>> &offset, std::vector<std::vector<double>> &gain)
{
	return CalibrateDetector(fileCsI2, boolCsI2, offset, gain);
}

int CalibMesytec::CalibrateSd1r(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileSd1r, boolSd1r, offset, gain);
}

int CalibMesytec::CalibrateSd1s(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileSd1s, boolSd1s, offset, gain);
}

int CalibMesytec::CalibrateSd2r(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileSd2r, boolSd2r, offset, gain);
}

int CalibMesytec::CalibrateSd2s(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileSd2s, boolSd2s, offset, gain);
}

int CalibMesytec::CalibrateSur(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileSur, boolSur, offset, gain);
}

int CalibMesytec::CalibrateSus(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileSus, boolSus, offset, gain);
}

int CalibMesytec::CalibrateYd(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileYd, boolYd, offset, gain);
}

int CalibMesytec::CalibrateYu(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileYu, boolYu, offset, gain);
}

int CalibMesytec::CalibrateZdx(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileZdx, boolZdx, offset, gain);
}

int CalibMesytec::CalibrateZdy(std::vector<float> &offset, std::vector<float> &gain)
{
	return CalibrateDetector(fileZdy, boolZdy, offset, gain);
}
