// ROOT analyzer
// detector handling

#include <stdio.h>
#include <sys/time.h>
#include <iostream>
#include <fstream>
#include <assert.h>
#include <signal.h>
#include <stdint.h>
#include <vector>
#include <array>

#include "TMidasEvent.h"
#include <TFile.h>
#include <TMath.h>
#include <TTree.h>
#include "TRandom3.h"
#include <TVector3.h>

#include "HandleMesytec.h"
#include "CalibPHYSICS.h"
#include "CalibMesytec.h"
#include "geometry.h"
#include "Globals.h"

int gMesytecnitems;
extern TEvent *IrisEvent;
extern TFile *treeFile;
extern TTree *tree;

CalibMesytec calMesy;
CalibPHYSICS calPhys;

geometry geoM;

constexpr double NaN = std::numeric_limits<double>::quiet_NaN();

Bool_t usePeds = 1; // 1 -> using pedestals instead of offsets for Silicon detectors AS
TVector3 aVector;
const int NChannels = 512;
const int NCsI2Group = 16;
const int NCsI1Group = 16;
const int NICChannels = 32;
const int NCsIChannels = 16;
const int NSd1rChannels = 24;
const int NSd1sChannels = 32;
const int NSd2rChannels = 24;
const int NSd2sChannels = 32;
const int NSurChannels = 32;
const int NSusChannels = 32;
const int NYdChannels = 128;
const int NYuChannels = 128;
const int NTrChannels = 3;
const int NZdxChannels = 16;
const int NZdyChannels = 16;

// AS Ion Chamber
float ICEnergy[32] = {0};
float ICADC[32] = {0};
std::vector<float> ICGain(NICChannels, 1);
std::vector<float> ICPed(NICChannels);

int TrADC[NTrChannels] = {0};
float TrEnergy[NTrChannels] = {0};
std::vector<float> TrGain(NTrChannels, 1);
std::vector<float> TrPed(NTrChannels);
// SSB
int SSBADC = 0;
float SSBEnergy = 0;
float SSBGain = 1;
float SSBPed = 0;
// Scintillator
int ScADC = 0;
float ScEnergy = 0;
float ScGain = 1;
float ScPed = 0;

int CsI1ADC[16] = {0};
float CsI1[16] = {0}; //, CsI1Energy2; //CsI energy
std::vector<std::vector<double>> CsI1Gain(NCsI1Group, std::vector<double>(NCsIChannels, 1));
std::vector<std::vector<double>> CsI1Ped(NCsI1Group, std::vector<double>(NCsIChannels));

int CsI2ADC[16] = {0};
float CsI2[16] = {0}; //, CsI2Energy2; //CsI energy
std::vector<std::vector<double>> CsI2Gain(NCsI2Group, std::vector<double>(NCsIChannels, 1));
std::vector<std::vector<double>> CsI2Ped(NCsI2Group, std::vector<double>(NCsIChannels));

// AS S3
int Sd1rADC[NSd1rChannels];
float Sd1r[NSd1rChannels];
std::vector<float> Sd1rGain(NSd1rChannels, 1);
std::vector<float> Sd1rOffset(NSd1rChannels);
std::vector<float> Sd1rPed(NSd1rChannels);
std::vector<float> Sd1rGain2(NSd1rChannels, 1);
std::vector<float> Sd1rOffset2(NSd1rChannels);

int Sd1sADC[NSd1sChannels];
float Sd1s[NSd1sChannels];
std::vector<float> Sd1sGain(NSd1sChannels, 1);
std::vector<float> Sd1sOffset(NSd1sChannels);
std::vector<float> Sd1sPed(NSd1sChannels);

int Sd2rADC[NSd2rChannels];
float Sd2r[NSd2rChannels];
std::vector<float> Sd2rGain(NSd2rChannels, 1);
std::vector<float> Sd2rOffset(NSd2rChannels);
std::vector<float> Sd2rPed(NSd2rChannels);

int Sd2sADC[NSd2sChannels];
float Sd2s[NSd2sChannels];
std::vector<float> Sd2sGain(NSd2sChannels, 1);
std::vector<float> Sd2sOffset(NSd2sChannels);
std::vector<float> Sd2sPed(NSd2sChannels);

int SurADC[NSurChannels];
float Sur[NSurChannels];
std::vector<float> SurGain(NSurChannels, 1);
std::vector<float> SurOffset(NSurChannels);
std::vector<float> SurPed(NSurChannels);

int SusADC[NSusChannels];
float Sus[NSusChannels];
std::vector<float> SusGain(NSusChannels, 1);
std::vector<float> SusOffset(NSusChannels);
std::vector<float> SusPed(NSusChannels);

int YdADC[NYdChannels] = {0};
float Yd[NYdChannels] = {0.};
std::vector<float> YdGain(NYdChannels, 1);
std::vector<float> YdOffset(NYdChannels);
std::vector<float> YdPedestal(NYdChannels);

int YuADC[NYuChannels] = {0};
float Yu[NYuChannels] = {0};
std::vector<float> YuGain(NYuChannels, 1);
std::vector<float> YuOffset(NYuChannels);
std::vector<float> YuPedestal(NYuChannels);

int ZdxADC[NZdxChannels];
float Zdx[NZdxChannels];
std::vector<float> ZdxGain(NZdxChannels, 1);
std::vector<float> ZdxOffset(NZdxChannels);
std::vector<float> ZdxPed(NZdxChannels);

int ZdyADC[NZdyChannels];
float Zdy[NZdyChannels];
std::vector<float> ZdyGain(NZdyChannels, 1);
std::vector<float> ZdyOffset(NZdyChannels);
std::vector<float> ZdyPed(NZdyChannels);

// Time dependent corrections
float SiTCorrFactor = 1.;
float ICTCorrFactor = 1.;
uint32_t adcThresh = 50;

int ydNo, yuNo;

// AS Total energies
float YdDistance = 0.;						  // distance from target in mm
float YdInnerRadius = 0., YdOuterRadius = 0.; // inner and outer radii in mm
float Sd1Distance = 0., Sd2Distance = 0.;	  // distance from target in mm
float SuDistance = 0., YuDistance = 0.;		  // distance from target in mm
float SdInnerRadius = 0., SdOuterRadius = 0.; // AS Inner and outer radii of an S3 detector (in mm).

Double_t xShift = 0; // 1.97;
Double_t yShift = 0; // 1.3;

TRandom3 fRandom(0);
Double_t rndm; // random number between 0 and 1 for each event

Double_t maxE = 0.;				  // used for energy sorting
Int_t maxCh = -1;				  // used for energy sorting
Double_t maxADC = 0.;			  // used for raw ADC sorting
Int_t maxADCch = -1;			  // used for raw ADC sorting
Double_t phi = 0., theta = 0.;	  // dummy variables for angles
Double_t xpos, ypos, radius = 0.; // dummy variables for positions

uint32_t modid, oformat, vpeak, resolution, evlength, timestamp;
uint32_t channel, overflow, ch;

bool isMesyCalib = false;

int clearDetectors()
{
	for (int j = 0; j < NICChannels; j++)
	{
		ICEnergy[j] = 0;
		ICADC[j] = 0;
	}
	for (int j = 0; j < NCsIChannels; j++)
	{
		//	CsI[j] = 0;
		CsI1[j] = 0;
		CsI2[j] = 0;
		CsI1ADC[j] = 0;
		CsI2ADC[j] = 0;
	}
	for (int j = 0; j < NSd1rChannels; j++)
	{
		Sd1r[j] = 0;
		Sd1rADC[j] = 0;
	}
	for (int j = 0; j < NSd1sChannels; j++)
	{
		Sd1s[j] = 0;
		Sd1sADC[j] = 0;
	}
	for (int j = 0; j < NSd2rChannels; j++)
	{
		Sd2r[j] = 0;
		Sd2rADC[j] = 0;
	}
	for (int j = 0; j < NSd2sChannels; j++)
	{
		Sd2s[j] = 0;
		Sd2sADC[j] = 0;
	}
	for (int j = 0; j < NYdChannels; j++)
	{
		Yd[j] = 0;
		YdADC[j] = 0;
	}
	for (int j = 0; j < NSurChannels; j++)
	{
		Sur[j] = 0;
		SurADC[j] = 0;
	}
	for (int j = 0; j < NSusChannels; j++)
	{
		Sus[j] = 0;
		SusADC[j] = 0;
	}
	for (int j = 0; j < NYuChannels; j++)
	{
		Yu[j] = 0;
		YuADC[j] = 0;
	}
	for (int j = 0; j < NTrChannels; j++)
	{
		TrADC[j] = 0;
		TrEnergy[j] = 0.;
	}
	for (int j = 0; j < NZdxChannels; j++)
	{
		ZdxADC[j] = 0;
		Zdx[j] = 0.;
	}
	for (int j = 0; j < NZdyChannels; j++)
	{
		ZdyADC[j] = 0;
		Zdy[j] = 0.;
	}

	SSBEnergy = 0;
	ScEnergy = 0;

	return 0;
}

void HandleMesytec(TMidasEvent &event, void *ptr, int nitems, int bank, IDet *pdet, TString CalibFile, bool gUseRaw)
{
	//std::cout << "Start: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 
	IDet det;
	uint32_t *data;
	int i, debug = 0, debug1 = 0;

	data = (uint32_t *)ptr;
	gMesytecnitems = nitems;

	// Loop over all the banks
	if (nitems != 0)
	{
		if (debug)
		{
			printf("Mesytec_ Evt#:%d nitems:%d\n", event.GetSerialNumber(), nitems);
		}

		for (i = 0; i < nitems; i++)
		{

			switch (data[i] & 0xFF000000)
			{
			case 0x40000000: // Header
				modid = ((data[i] & 0xFF0000) >> 16);
				oformat = (data[i] & 0x8000) ? 1 : 0;
				resolution = ((data[i] & 0x7000) >> 12);
				evlength = (data[i] & 0xFFF);

				if (debug)
				{
					printf("Header: id:%d of:%d res:%d el:%d\n", modid, oformat, resolution, evlength);
				}
				break;
			case 0xC0000000: // Trailer Event
			case 0xD0000000: // Trailer Event
			case 0xE0000000: // Trailer Event
			case 0xF0000000: // Trailer Event
				timestamp = data[i] & 0x3FFFFFFF;
				// if (debug) {
				//   printf("Trailer: id:%d of:%d res:%d el:%d ts:%d\n"
				// 	   , modid, oformat, resolution, evlength, timestamp);
				// }

				break;
			case 0x04000000: // Data[I] Event
				channel = ((data[i] & 0x001F0000) >> 16);

				if ((channel >= 0) && (channel < 16))
					channel = 15 - channel; // AS Flipping channels 1-16 in shapers (due to preamp box channel flipping issue) 0->15, 1->14, ..., 15->0
				else if ((channel > 15) && (channel < 32))
					channel = 47 - channel; // AS Flipping channels 17-32 in shapers (due to preamp box channel flipping issue) 16->31, 17->30, ...,31->16

				overflow = (data[i] & 0x4000) ? 1 : 0;
				vpeak = (data[i] & 0x1FFF);

				if (debug1 && modid == 1)
					printf("Evt#:%d items:%d - data[%d]: %d / 0x%x\n", event.GetSerialNumber(), NChannels, i, data[i], data[i]);

				if (debug1 && modid == 1)
					printf("Data: ch:%d id:%d val:%f\n", channel, modid, (float)vpeak);

				// Ionization Chamber
				if ((modid == 0))
				{ //&& (vpeak > adcThresh) && (vpeak<3840)){
					ICADC[channel] = vpeak;
					ICEnergy[channel] = ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5) - ICPed[channel]) * ICGain[channel];
					if (channel == 18)
					{
						ScADC = vpeak;
						ScEnergy = (float(vpeak) + gRandomise * fRandom.Uniform(-0.5, 0.5) - ScPed) * ScGain;
					}
					if (channel == 21)
					{
						TrADC[0] = vpeak;
						TrEnergy[0] = (float(vpeak) + gRandomise * fRandom.Uniform(-0.5, 0.5) - TrPed[0]) * TrGain[0];
					}
					if (channel == 22)
					{
						TrADC[1] = vpeak;
						TrEnergy[1] = (float(vpeak) + gRandomise * fRandom.Uniform(-0.5, 0.5) - TrPed[1]) * TrGain[1];
					}
					if (channel == 23)
					{
						TrADC[2] = vpeak;
						TrEnergy[2] = (float(vpeak) + gRandomise * fRandom.Uniform(-0.5, 0.5) - TrPed[2]) * TrGain[2];
					}
					if (channel == 31)
					{
						SSBADC = vpeak;
						SSBEnergy = (float(vpeak) + gRandomise * fRandom.Uniform(-0.5, 0.5) - SSBPed) * SSBGain;
					}
				}

				// CsI
				if (modid == 1 && vpeak > adcThresh && vpeak < 3840)
				{
					if (channel < 16)
					{
						CsI1[channel] = (float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5);
						CsI1ADC[channel] = (float)vpeak;
					}
					else if (channel >= 16)
					{
						CsI2[channel - 16] = (float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5);
						CsI2ADC[channel - 16] = (float)vpeak;
					}
				}

				//std::cout << "doing S3 calib" << std::endl;
				// Second downstream S3 detector, rings
				if (modid == 2 && vpeak > adcThresh && vpeak < 3840 && channel < NSd2rChannels)
				{
					Sd2rADC[channel] = vpeak;
					if (channel < 16)
						ZdyADC[channel] = vpeak;
					if (!usePeds)
					{
						Sd2r[channel] = Sd2rOffset[channel] + Sd2rGain[channel] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
						if (channel < 16)
							Zdy[channel] = ZdyOffset[channel] + ZdyGain[channel] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
					}
					else if (usePeds)
					{
						Sd2r[channel] = Sd2rGain[channel] * (((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5)) - Sd2rPed[channel]);
						if (channel < 16)
							Zdy[channel] = ZdyGain[channel] * (((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5)) - ZdyPed[channel]);
					}
				}
				//std::cout << "End SD2R: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

				// Second downstream S3 detector, segments
				if (modid == 3 && vpeak > adcThresh && vpeak < 3840)
				{
					Sd2sADC[channel] = vpeak;
					{
						ch = (channel == 0) ? 0 : 32 - channel;
					}
					if (channel < 8)
						ZdxADC[7 - channel] = vpeak;
					if (channel > 7 && channel < 16)
						ZdxADC[channel] = vpeak;
					if (!usePeds)
					{
						Sd2s[ch] = Sd2sOffset[ch] + Sd2sGain[ch] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
						if (channel < 8)
							Zdx[7 - channel] = ZdxOffset[7 - channel] + ZdxGain[7 - channel] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
						if (channel > 7 && channel < 16)
							Zdx[channel] = ZdxOffset[channel] + ZdxGain[channel] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
					}
					else if (usePeds)
					{
						Sd2s[ch] = Sd2sGain[channel] * (((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5)) - Sd2sPed[channel]);
						if (channel < 8)
							Zdx[7 - channel] = ZdxGain[7 - channel] * (((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5)) - ZdxPed[7 - channel]);
						if (channel > 7 && channel < 16)
							Zdx[channel] = ZdxGain[channel] * (((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5)) - ZdxPed[channel]);
					}
				}
				//std::cout << "End SD2S: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

				// First downstream S3 detector, rings
				if (modid == 4 && vpeak > adcThresh && vpeak < 3840 && channel < NSd1rChannels)
				{
					Sd1rADC[channel] = vpeak;
					if (!usePeds)
					{
						Sd1r[channel] = Sd1rOffset[channel] + Sd1rGain[channel] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
					}
					else if (usePeds)
					{
						Sd1r[channel] = Sd1rGain[channel] * (((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5)) - Sd1rPed[channel]);
					}
					//std::cout << "channel: " << channel << std::endl;
				}
				//std::cout << "End SD1R: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 
				// First downstream S3 detector, segments
				if (modid == 5 && vpeak > adcThresh && vpeak < 3840)
				{
					Sd1sADC[channel] = vpeak;
					if (!usePeds)
					{
						Sd1s[channel] = Sd1sOffset[channel] + Sd1sGain[channel] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
					}
					else if (usePeds)
					{
						Sd1s[channel] = Sd1sGain[channel] * (((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5)) - Sd1sPed[channel]);
					}
				}
				//std::cout << "End SD1S: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

				//std::cout << "doing YY calib" << std::endl;
				// Downstream YY1 detector
				// if (modid>5 && modid<10 && vpeak>adcThresh  && vpeak<3500){
				if (modid > 5 && modid < 10 && vpeak > adcThresh && vpeak < 3840)
				{
					YdADC[channel + (modid - 6) * 32] = vpeak;
					if (!usePeds)
					{
						Yd[channel + (modid - 6) * 32] = YdOffset[channel + (modid - 6) * 32] + YdGain[channel + (modid - 6) * 32] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
					}
					else
					{
						Yd[channel + (modid - 6) * 32] = YdGain[channel + (modid - 6) * 32] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5) - YdPedestal[channel + (modid - 6) * 32]);
					}
					if (channel < 16)
						ydNo = (modid - 6) * 2 + 1; // Yd number
					if (channel > 15)
						ydNo = (modid - 6) * 2 + 2;
				}
				//std::cout << "End YY1 D: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

				// Upstream S3 detector, rings
				if (modid == 10 && vpeak > adcThresh && vpeak < 3840)
				{
					SurADC[channel] = vpeak;
					if (!usePeds)
					{
						Sur[channel] = SurOffset[channel] + SurGain[channel] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
					}
					else if (usePeds)
					{
						Sur[channel] = SurGain[channel] * (((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5)) - SurPed[channel]);
					}
				}
				//std::cout << "End Sur: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

				// Upstream S3 detector, segments
				if (modid == 11 && vpeak > adcThresh && vpeak < 3840)
				{
					SusADC[channel] = vpeak;
					if (!usePeds)
					{
						Sus[channel] = SusOffset[channel] + SusGain[channel] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
					}
					else if (usePeds)
					{
						Sus[channel] = SusGain[channel] * (((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5)) - SusPed[channel]);
					}
				}
				//std::cout << "End Sus: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

				// Upstream YY1 detector
				if (modid > 11 && modid < 16 && vpeak > adcThresh && vpeak < 3840)
				{
					YuADC[channel + (modid - 12) * 32] = vpeak;
					if (!usePeds)
					{
						Yu[channel + (modid - 12) * 32] = YuOffset[channel + (modid - 12) * 32] + YuGain[channel + (modid - 12) * 32] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5));
					}
					else
					{
						Yu[channel + (modid - 12) * 32] = YuGain[channel + (modid - 12) * 32] * ((float)vpeak + gRandomise * fRandom.Uniform(-0.5, 0.5) - YuPedestal[channel + (modid - 12) * 32]);
					}
					if (channel < 16)
						yuNo = (modid - 12) * 2 + 1; // Yu number
					if (channel > 15)
						yuNo = (modid - 12) * 2 + 2;
				}
				//std::cout << "End YY1 U: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

				break;
			} // switch
		} // for loop

	} // nitems != 0

	// After looping over banks, fill the root tree
	// Detector hits are sorted by energy, then copied to the root tree

	det.Clear(); // make sure root variables are empty

	if (bank == 5)
	{

		// 1st downstream S3, ring side
		// correct for charge sharing. Check if two neighbouring channels have a signal, then add them up.
		// Charge sharing carried out first as Charge in Sd1 affects Charge in Sd2
		for (Int_t i = 0; i < 24; i++)
		{
			for (Int_t j = 0; j < 24; j++)
			{
				if (j - i == 1)
				{
					if (Sd1r[i] > 0 && Sd1r[j] > 0)
					{
						if (Sd1r[i] > Sd1r[j])
						{
							Sd1r[i] += Sd1r[j];
							Sd1r[j] = 0;
							det.TSd1rNeighbour.push_back(1);
							i++;
							j++;
						}
						else if (Sd1r[i] < Sd1r[j])
						{
							Sd1r[j] += Sd1r[i];
							Sd1r[i] = 0;
							det.TSd1rNeighbour.push_back(1);
							i++;
							j++;
						}
					}
				}
			}
		}

		for (Int_t i = 0; i < NSd1rChannels; i++)
		{
			maxE = 0.;
			maxCh = -1;
			for (Int_t j = 0; j < NSd1rChannels; j++)
			{
				if (Sd1r[j] > maxE)
				{
					maxE = Sd1r[j];
					maxCh = j;
				}
			}
			if (maxE > 0.)
			{
				det.TSd1rMul++;
				det.TSd1rEnergy.push_back(Sd1r[maxCh]);
				if (gUseRaw)
					det.TSd1rADC.push_back(Sd1rADC[maxCh]);
				det.TSd1rChannel.push_back(maxCh);
				// det.TSd1rNeighbour.push_back(-1);
				rndm = fRandom.Rndm(); // random number between 0 and 0.99 for each event
				theta = TMath::RadToDeg() * atan((geoM.SdInnerRadius * (24. - maxCh - rndm) + geoM.SdOuterRadius * (maxCh + rndm)) / 24. / geoM.Sd1Distance);
				det.TSd1Theta.push_back(theta); // AS theta angle for Sd (24 - number of rings
				Sd1r[maxCh] = 0.;
				Sd1rADC[maxCh] = 0;
			}
			else
				break;
		}

		// 1st downstream S3, sector side
		// correct for charge sharing. Check if two neighbouring channels have a signal, then add them up.
		// Charge sharing carried out first as Charge in Sd1 affects Charge in Sd2
		for (Int_t i = 0; i < 32; i++)
		{
			for (Int_t j = 0; j < 32; j++)
			{
				if (j - i == 1 || j - i == 31)
				{
					if (Sd1s[i] > 0 && Sd1s[j] > 0)
					{
						if (Sd1s[i] > Sd1s[j])
						{
							Sd1s[i] += Sd1s[j];
							Sd1s[j] = 0;
							det.TSd1sNeighbour.push_back(1);
							i++;
							j++;
						}
						else if (Sd1s[i] < Sd1s[j])
						{
							Sd1s[j] += Sd1s[i];
							Sd1s[i] = 0;
							det.TSd1sNeighbour.push_back(1);
							i++;
							j++;
						}
					}
				}
			}
		}

		for (Int_t i = 0; i < NSd1sChannels; i++)
		{
			maxE = 0.;
			maxCh = -1;
			for (Int_t j = 0; j < NSd1sChannels; j++)
			{
				if (Sd1s[j] > maxE)
				{
					maxE = Sd1s[j];
					maxCh = j;
				}
			}

			if (maxE > 0.)
			{
				det.TSd1sMul++;
				det.TSd1sEnergy.push_back(Sd1s[maxCh]);
				if (gUseRaw)
					det.TSd1sADC.push_back(Sd1sADC[maxCh]);
				det.TSd1sChannel.push_back(maxCh);
				// det.TSd1sNeighbour.push_back(-1);
				phi = -180. + 360. * maxCh / 32.;
				rndm = fRandom.Rndm(); // random number between 0 and 0.99 for each event
				det.TSd1Phi.push_back(phi + 11.25 * rndm);
				Sd1s[maxCh] = 0.;
				Sd1sADC[maxCh] = 0;
			}
			else
				break;
		}

		// 2nd downstream S3, ring side
		// correct for charge sharing. Check if two neighbouring channels have a signal, then add them up.
		// Charge sharing carried out first as Charge in Sd1 affects Charge in Sd2
		for (Int_t i = 0; i < 24; i++)
		{
			for (Int_t j = 0; j < 24; j++)
			{
				if (j - i == 1)
				{
					if (Sd2r[i] > 0 && Sd2r[j] > 0)
					{
						if (Sd2r[i] > Sd2r[j])
						{
							Sd2r[i] += Sd2r[j];
							Sd2r[j] = 0;
							det.TSd2rNeighbour.push_back(1);
							i++;
							j++;
						}
						else if (Sd2r[i] < Sd2r[j])
						{
							Sd2r[j] += Sd2r[i];
							Sd2r[i] = 0;
							det.TSd2rNeighbour.push_back(1);
							i++;
							j++;
						}
					}
				}
			}
		}

		det.TSd2rEnergy.resize(det.TSd1rMul, NaN);
		det.TSd2rChannel.resize(det.TSd1rMul, -1);
		det.TSd2Theta.resize(det.TSd1rMul, NaN);
		// int Sd2rxhit = 0;
		for (Int_t i = 0; i < NSd2rChannels; i++)
		{
			maxE = 3840.;
			maxCh = -1;
			for (Int_t j = 0; j < NSd2rChannels; j++)
			{
				if (Sd2r[j] < maxE && Sd2r[j] > 0)
				{
					maxE = Sd2r[j];
					maxCh = j;
				}
			}

			if (maxE > 0.01 && maxE < 3840)
			{
				det.TSd2rMul++;
				if (gUseRaw)
					det.TSd2rADC.push_back(Sd2rADC[maxCh]);
				// det.TSd2rNeighbour.push_back(-1);
				rndm = fRandom.Rndm(); // random number between 0 and 0.99 for each event
				theta = TMath::RadToDeg() * atan((geoM.SdInnerRadius * (24. - maxCh - rndm) + geoM.SdOuterRadius * (maxCh + rndm)) / 24. / (geoM.Sd1Distance + 14.8));
				if (det.TSd1rMul > 0)
				{
					for (Int_t k = 0; k < det.TSd1rMul; k++)
					{
						if ((maxCh - det.TSd1rChannel.at(k)) >= 0 && (maxCh - det.TSd1rChannel.at(k)) <= 2)
						{ // Sd1rChannel match Sd2rChannel+2
							if (std::isnan(det.TSd2rEnergy.at(k)))
							{ // Sd1rChannel match Sd2rChannel+2. Check if there is already an energy in the hit
								det.TSd2rEnergy.at(k) = Sd2r[maxCh];
								det.TSd2rChannel.at(k) = maxCh;
								det.TSd2Theta.at(k) = theta;
								Sd2r[maxCh] = 0.;
								Sd2rADC[maxCh] = 0;
								break;
							}
						}
					}
				}
				if (Sd2r[maxCh] != 0)
				{ // Sd1rChannel does not match Sd2rChannel+2. Place energy in TSd1rhit++;
					det.TSd2rEnergy.push_back(Sd2r[maxCh]);
					det.TSd2rChannel.push_back(maxCh);
					det.TSd2Theta.push_back(theta);

					Sd2r[maxCh] = 0.;
					Sd2rADC[maxCh] = 0;
				}
			}
			else
				break;
		}

		// 2nd downstream S3, sector side
		// correct for charge sharing. Check if two neighbouring channels have a signal, then add them up.
		// Charge sharing carried out first as Charge in Sd1 affects Charge in Sd2
		for (Int_t i = 0; i < 32; i++)
		{
			for (Int_t j = 0; j < 32; j++)
			{
				if (j - i == 1 || j - i == 31)
				{
					if (Sd2s[i] > 0 && Sd2s[j] > 0)
					{
						if (Sd2s[i] > Sd2s[j])
						{
							Sd2s[i] += Sd2s[j];
							Sd2s[j] = 0;
							det.TSd2sNeighbour.push_back(1);
							i++;
							j++;
						}
						else if (Sd2s[i] < Sd2s[j])
						{
							Sd2s[j] += Sd2s[i];
							Sd2s[i] = 0;
							det.TSd2sNeighbour.push_back(1);
							i++;
							j++;
						}
					}
				}
			}
		}

		det.TSd2sEnergy.resize(det.TSd1sMul, NaN);
		det.TSd2sChannel.resize(det.TSd1sMul, -1);
		det.TSd2Phi.resize(det.TSd1sMul, NaN);
		// int Sd2sxhit = 0;
		for (Int_t i = 0; i < NSd2sChannels; i++)
		{
			maxE = 3840;
			maxCh = -1;
			for (Int_t j = 0; j < NSd2sChannels; j++)
			{
				if (Sd2s[j] < maxE && Sd2s[j] > 0)
				{
					maxE = Sd2s[j];
					maxCh = j;
				}
			}

			if (maxE > 0.01 && maxE < 3840)
			{
				det.TSd2sMul++;
				if (gUseRaw)
					det.TSd2sADC.push_back(Sd2sADC[maxCh]);
				/// det.TSd2sNeighbour.push_back(-1);
				phi = 180. - 360. * maxCh / 32.;
				rndm = fRandom.Rndm(); // random number between 0 and 0.99 for each event
				if (det.TSd1sMul > 0)
				{
					for (Int_t k = 0; k < det.TSd1sMul; k++)
					{
						if ((maxCh - det.TSd1sChannel.at(k)) == -1 || (maxCh - det.TSd1sChannel.at(k)) == 0 || (maxCh - det.TSd1sChannel.at(k)) == 1 || (maxCh - det.TSd1sChannel.at(k)) == 31 || (maxCh - det.TSd1sChannel.at(k)) == -31)
						{ // Check if Sd1sChannel matches
							if (std::isnan(det.TSd2sEnergy.at(k)))
							{ // Sd1sChannel match Sd2sChannel. Check if there is already an energy in the hit
								det.TSd2sEnergy.at(k) = Sd2s[maxCh];
								det.TSd2sChannel.at(k) = maxCh;
								det.TSd2Phi.at(k) = (phi - 11.25 * rndm);
								Sd2s[maxCh] = 0.;
								Sd2sADC[maxCh] = 0;
								break;
							}
						}
					}
				}
				if (Sd2s[maxCh] != 0)
				{ // Sd1sChannel does not match Sd2rChannel of if hit not assigned. Place energy in TSd1sMul++;
					det.TSd2sEnergy.push_back(Sd2s[maxCh]);
					det.TSd2sChannel.push_back(maxCh);
					det.TSd2Phi.push_back(phi - 11.25 * rndm);

					Sd2s[maxCh] = 0.;
					Sd2sADC[maxCh] = 0;
				}
			}
			else
				break;
		}

		// Downstream YY1
		for (Int_t i = 0; i < NYdChannels; i++)
		{
			maxE = 0.;
			maxCh = -1;
			for (Int_t j = 0; j < NYdChannels; j++)
			{
				if (Yd[j] > maxE)
				{
					maxE = Yd[j];
					maxCh = j;
				}
			}

			if (maxE > 0.)
			{
				det.TYdMul++;
				det.TYdEnergy.push_back(Yd[maxCh]);
				if (gUseRaw)
					det.TYdADC.push_back(YdADC[maxCh]);
				det.TYdChannel.push_back(maxCh);
				det.TYdNeighbour.push_back(-1);
				det.TYdNo.push_back(int(maxCh / 16));
				det.TYdRing.push_back(maxCh % 16);
				rndm = fRandom.Rndm();
				theta = TMath::RadToDeg() * atan((geoM.YdInnerRadius * (16. - maxCh % 16 - rndm) + geoM.YdOuterRadius * (maxCh % 16 + rndm)) / 16. / geoM.YdDistance);
				det.TYdTheta.push_back(theta);

				phi = 90. + 1.75 - 360. * (maxCh / 16) / 8.;
				rndm = 44.8 * fRandom.Rndm();
				phi = phi - 22.4 + rndm;
				phi = (phi < -180.) ? phi + 360. : phi;
				det.TYdPhi.push_back(phi);

				Yd[maxCh] = 0.;
				YdADC[maxCh] = 0;
			}
			else
				break;
		}

		// correct for charge sharing. Check if two neighbouring channels have a signal, then add them up.
		for (Int_t i = 0; i < det.TYdMul; i++)
		{
			if (det.TYdMul > i + 1)
			{
				for (Int_t j = i + 1; j < det.TYdMul; j++)
				{
					if (TMath::Abs(det.TYdChannel.at(i) - det.TYdChannel.at(j)) == 1 && det.TYdNo.at(i) - det.TYdNo.at(j) == 0)
					{
						det.TYdEnergy.at(i) += det.TYdEnergy.at(j);
						det.TYdNeighbour.at(i) = det.TYdChannel.at(j);
						det.TYdMul--;
						det.TYdEnergy.erase(det.TYdEnergy.begin() + j);
						det.TYdChannel.erase(det.TYdChannel.begin() + j);
						det.TYdNeighbour.erase(det.TYdNeighbour.begin() + j);
						det.TYdNo.erase(det.TYdNo.begin() + j);
						det.TYdRing.erase(det.TYdRing.begin() + j);
						det.TYdTheta.erase(det.TYdTheta.begin() + j);
						break;
					}
				}
			}
			if (det.TYdMul >= i)
				break;
		}

		// Zero-degree DSSD, vertical strips
		for (Int_t i = 0; i < NZdxChannels; i++)
		{
			maxE = 0.;
			maxCh = -1;
			for (Int_t j = 0; j < NZdxChannels; j++)
			{
				if (Zdx[j] > maxE)
				{
					maxE = Zdx[j];
					maxCh = j;
				}
			}

			if (maxE > 0.)
			{
				det.TZdxMul++;
				det.TZdxEnergy.push_back(Zdx[maxCh]);
				if (gUseRaw)
					det.TZdxADC.push_back(ZdxADC[maxCh]);
				det.TZdxChannel.push_back(maxCh);
				xpos = (maxCh - 8) * 3. + 1.5;
				det.TZdxPos.push_back(xpos);
				// rndm = 0.99*fRandom.Rndm(); //random number between 0 and 0.99 for each event
				// theta = TMath::RadToDeg()*atan((geoM.SdInnerRadius*(24.-maxCh-rndm)+geoM.SdOuterRadius*(maxCh+rndm))/24./(geoM.Sd1Distance+14.8));
				// det.TSd2Theta.push_back(theta); //AS theta angle for Sd (24 - number of rings)

				Zdx[maxCh] = 0.;
				ZdxADC[maxCh] = 0;
			}
			else
				break;
		}

		// Zero-degree DSSD, horizontal strips
		for (Int_t i = 0; i < NZdyChannels; i++)
		{
			maxE = 0.;
			maxCh = -1;
			for (Int_t j = 0; j < NZdyChannels; j++)
			{
				if (Zdy[j] > maxE)
				{
					maxE = Zdy[j];
					maxCh = j;
				}
			}

			if (maxE > 0.)
			{
				det.TZdyMul++;
				det.TZdyEnergy.push_back(Zdy[maxCh]);
				if (gUseRaw)
					det.TZdyADC.push_back(ZdyADC[maxCh]);
				det.TZdyChannel.push_back(maxCh);
				ypos = (maxCh - 8) * 3. + 1.5;
				det.TZdyPos.push_back(ypos);
				// phi = 180.-360.*maxCh/32.;
				// rndm = 0.99*fRandom.Rndm(); //random number between 0 and 0.99 for each event
				// det.TSd2Phi.push_back(phi-11.25*rndm);

				Zdy[maxCh] = 0.;
				ZdyADC[maxCh] = 0;
			}
			else
				break;
		}

		det.TZdMul = (det.TZdyMul < det.TZdxMul) ? det.TZdyMul : det.TZdxMul;
		for (Int_t i = 0; i < det.TZdMul; i++)
		{
			radius = TMath::Sqrt(det.TZdxPos.at(i) * det.TZdxPos.at(i) + det.TZdyPos.at(i) * det.TZdyPos.at(i));
			det.TZdR.push_back(radius);
			theta = TMath::ATan2(radius, (geoM.Sd1Distance + 29.3)) * TMath::RadToDeg();
			det.TZdTheta.push_back(theta);
			phi = TMath::ATan2(det.TZdyPos.at(i), det.TZdxPos.at(i)) * TMath::RadToDeg();
			det.TZdPhi.push_back(phi);
		}

		//std::cout << "doing CsI calib" << std::endl;
		// CsI
		det.TCsI1Energy.resize(det.TYdMul, NaN);
		det.TCsI2Energy.resize(det.TYdMul, NaN);
		det.TCsI1Channel.resize(det.TYdMul, -1);
		det.TCsI1Phi.resize(det.TYdMul, NaN);
		for (Int_t i = 0; i < NCsIChannels; i++)
		{
			maxE = 0.;
			maxCh = 0;
			for (Int_t j = 0; j < NCsIChannels; j++)
			{
				if (CsI1[j] > maxE)
				{
					maxE = CsI1[j];
					maxCh = j;
				}
			}

			if (maxE > 0.01)
			{
				if (det.TYdMul > 0)
				{
					for (Int_t l = 0; l < det.TYdMul; l++)
					{
						if (((maxCh / 2) - det.TYdNo.at(l)) == 0)
						{ // checks whether CsI sector matches the Yd Sector
							det.TCsI1Mul++;
							int m = (det.TYdChannel.at(l) % 16) / (16 / NCsI1Group);
							//std::cout << "m: " << m << "; maxCh: " << maxCh << "; CsI1Ped.size: " << CsI1Ped.size() << "; CsI1Ped[0].size: " << CsI1Ped[0].size() << std::endl; 
							det.TCsI1Energy.at(l) = (CsI1[maxCh] - CsI1Ped[m][maxCh]) * CsI1Gain[m][maxCh];
							det.TCsI1Channel.at(l) = maxCh;
							if (gUseRaw)
								det.TCsI1ADC.push_back(CsI1ADC[maxCh]);
							phi = 90. + 1.75 - 360. * maxCh / 16.;
							rndm = 22.4 * fRandom.Rndm();
							phi = phi - 11.2 + rndm;
							phi = (phi < -180.) ? phi + 360. : phi;
							det.TCsI1Phi.at(l) = phi;
							det.TYdPhi.at(l) = phi;
						}
					}
				}
				else
				{ // We cannot calibrate the signal, but ADC value is still stored
					det.TCsI1Energy.push_back(0);
					if (gUseRaw)
						det.TCsI1ADC.push_back(CsI1ADC[maxCh]);
					det.TCsI1Channel.push_back(maxCh);
					phi = 90. + 1.75 - 360. * maxCh / 16.;
					rndm = 22.4 * fRandom.Rndm();
					phi = phi - 11.2 + rndm;
					phi = (phi < -180.) ? phi + 360. : phi;
					det.TCsI1Phi.push_back(phi);
				}
				CsI1[maxCh] = 0.;
				CsI1ADC[maxCh] = 0;
			}
			else
				break;
		}

		det.TCsI1Energy.resize(det.TYdMul, NaN);
		det.TCsI1Channel.resize(det.TYdMul, -1);
		det.TCsI1Phi.resize(det.TYdMul, NaN);
		for (Int_t i = 0; i < NCsIChannels; i++)
		{
			maxE = 0.;
			maxCh = 0;
			for (Int_t j = 0; j < NCsIChannels; j++)
			{
				if (CsI1[j] > maxE)
				{
					maxE = CsI1[j];
					maxCh = j;
				}
			}

			if (maxE > 0.01)
			{
				if (det.TYdMul > 0)
				{
					for (Int_t l = 0; l < det.TYdMul; l++)
					{
						if (((maxCh / 2) - det.TYdNo.at(l)) == 0)
						{ // checks whether CsI sector matches the Yd Sector
							det.TCsI1Mul++;
							int m = (det.TYdChannel.at(l) % 16) / (16 / NCsI1Group);
							//std::cout << "m: " << m << "; maxCh: " << maxCh << "; CsI1Ped.size: " << CsI1Ped.size() << "; CsI1Ped[0].size: " << CsI1Ped[0].size() << std::endl; 
							det.TCsI1Energy.at(l) = (CsI1[maxCh] - CsI1Ped[m][maxCh]) * CsI1Gain[m][maxCh];
							det.TCsI1Channel.at(l) = maxCh;
							if (gUseRaw)
								det.TCsI1ADC.push_back(CsI1ADC[maxCh]);
							phi = 90. + 1.75 - 360. * maxCh / 16.;
							rndm = 22.4 * fRandom.Rndm();
							phi = phi - 11.2 + rndm;
							phi = (phi < -180.) ? phi + 360. : phi;
							det.TCsI1Phi.at(l) = phi;
							det.TYdPhi.at(l) = phi;
						}
					}
				}
				else
				{ // We cannot calibrate the signal, but ADC value is still stored
					det.TCsI1Energy.push_back(0);
					if (gUseRaw)
						det.TCsI1ADC.push_back(CsI1ADC[maxCh]);
					det.TCsI1Channel.push_back(maxCh);
					phi = 90. + 1.75 - 360. * maxCh / 16.;
					rndm = 22.4 * fRandom.Rndm();
					phi = phi - 11.2 + rndm;
					phi = (phi < -180.) ? phi + 360. : phi;
					det.TCsI1Phi.push_back(phi);
				}
				CsI1[maxCh] = 0.;
				CsI1ADC[maxCh] = 0;
			}
			else
				break;
		}

		det.TCsI2Energy.resize(det.TYdMul, NaN);
		det.TCsI2Channel.resize(det.TYdMul, -1);
		det.TCsI2Phi.resize(det.TYdMul, NaN);
		for (Int_t i = 0; i < NCsIChannels; i++)
		{
			maxE = 0.;
			maxCh = 0;
			for (Int_t j = 0; j < NCsIChannels; j++)
			{
				if (CsI2[j] > maxE)
				{
					maxE = CsI2[j];
					maxCh = j;
				}
			}

			if (maxE > 0.01)
			{
				if (det.TYdMul > 0)
				{
					for (Int_t l = 0; l < det.TYdMul; l++)
					{
						if (((maxCh / 2) - det.TYdNo.at(l)) == 0)
						{ // checks whether CsI sector matches the Yd Sector
							det.TCsI2Mul++;
							int m = (det.TYdChannel.at(l) % 16) / (16 / NCsI2Group);
							//std::cout << "m: " << m << "; maxCh: " << maxCh << "; CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 
							det.TCsI2Energy.at(l) = (CsI2[maxCh] - CsI2Ped[m][maxCh]) * CsI2Gain[m][maxCh];
							det.TCsI2Channel.at(l) = maxCh;
							if (gUseRaw)
								det.TCsI2ADC.push_back(CsI2ADC[maxCh]);
							phi = 90. + 1.75 - 360. * maxCh / 16.;
							rndm = 22.4 * fRandom.Rndm();
							phi = phi - 11.2 + rndm;
							phi = (phi < -180.) ? phi + 360. : phi;
							det.TCsI2Phi.at(l) = phi;
						}
					}
				}
				else
				{ // We cannot calibrate the signal, but ADC value is still stored
					det.TCsI2Energy.push_back(0);
					if (gUseRaw)
						det.TCsI2ADC.push_back(CsI2ADC[maxCh]);
					det.TCsI2Channel.push_back(maxCh);
					phi = 90. + 1.75 - 360. * maxCh / 16.;
					rndm = 22.4 * fRandom.Rndm();
					phi = phi - 11.2 + rndm;
					phi = (phi < -180.) ? phi + 360. : phi;
					det.TCsI2Phi.push_back(phi);
				}
				CsI2[maxCh] = 0.;
				CsI2ADC[maxCh] = 0;
			}
			else
				break;
		}
		//std::cout << "done CsI calib" << std::endl;
		//std::cout << "Calibs Done: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

		// Upstream S3, ring side
		for (Int_t i = 0; i < NSurChannels; i++)
		{
			maxE = 0.;
			maxCh = -1;
			for (Int_t j = 0; j < NSurChannels; j++)
			{
				if (Sur[j] > maxE)
				{
					maxE = Sur[j];
					maxCh = j;
				}
			}

			if (maxE > 0.)
			{
				det.TSurMul++;
				det.TSurEnergy.push_back(Sur[maxCh]);
				if (gUseRaw)
					det.TSurADC.push_back(SurADC[maxCh]);
				det.TSurChannel.push_back(maxCh);
				det.TSurNeighbour.push_back(-1);
				rndm = fRandom.Rndm(); // random number between 0 and 0.99 for each event
				theta = TMath::RadToDeg() * atan((geoM.SdInnerRadius * (maxCh + rndm) + geoM.SdOuterRadius * (24 - maxCh - rndm)) / 24. / (geoM.SuDistance)) + 180.;
				det.TSuTheta.push_back(theta); // AS theta angle for Sd (24 - number of rings)

				Sur[maxCh] = 0.;
				SurADC[maxCh] = 0;
			}
			else
				break;
		}

		// correct for charge sharing. Check if two neighbouring channels have a signal, then add them up.
		for (Int_t i = 0; i < det.TSurMul; i++)
		{
			if (det.TSurMul > i + 1)
			{
				for (Int_t j = i + 1; j < det.TSurMul; j++)
				{
					if (TMath::Abs(det.TSurChannel.at(i) - det.TSurChannel.at(j)) == 1)
					{
						det.TSurEnergy.at(i) += det.TSurEnergy.at(j);
						det.TSurNeighbour.at(i) = det.TSurChannel.at(j);
						det.TSurMul--;
						det.TSurEnergy.erase(det.TSurEnergy.begin() + j);
						det.TSurChannel.erase(det.TSurChannel.begin() + j);
						det.TSurNeighbour.erase(det.TSurNeighbour.begin() + j);
						det.TSuTheta.erase(det.TSuTheta.begin() + j);
						break;
					}
				}
			}
			if (det.TSurMul >= i)
				break;
		}

		// Upstream S3, sector side
		for (Int_t i = 0; i < NSusChannels; i++)
		{
			maxE = 0.;
			maxCh = -1;
			for (Int_t j = 0; j < NSusChannels; j++)
			{
				if (Sus[j] > maxE)
				{
					maxE = Sus[j];
					maxCh = j;
				}
			}

			if (maxE > 0.)
			{
				det.TSusMul++;
				det.TSusEnergy.push_back(Sus[maxCh]);
				if (gUseRaw)
					det.TSusADC.push_back(SusADC[maxCh]);
				det.TSusChannel.push_back(maxCh);
				det.TSusNeighbour.push_back(-1);
				phi = 180. - 360. * maxCh / 32.;
				rndm = fRandom.Rndm(); // random number between 0 and 0.99 for each event
				det.TSuPhi.push_back(phi - 11.25 * rndm);

				Sus[maxCh] = 0.;
				SusADC[maxCh] = 0;
			}
			else
				break;
		}

		// correct for charge sharing. Check if two neighbouring channels have a signal, then add them up.
		for (Int_t i = 0; i < det.TSusMul; i++)
		{
			if (det.TSusMul > i + 1)
			{
				for (Int_t j = i + 1; j < det.TSusMul; j++)
				{
					if (TMath::Abs(det.TSusChannel.at(i) - det.TSusChannel.at(j)) == 1 || TMath::Abs(det.TSusChannel.at(i) - det.TSusChannel.at(j)) == 31)
					{
						det.TSusEnergy.at(i) += det.TSusEnergy.at(j);
						det.TSusNeighbour.at(i) = det.TSusChannel.at(j);
						det.TSusMul--;
						det.TSusEnergy.erase(det.TSusEnergy.begin() + j);
						det.TSusChannel.erase(det.TSusChannel.begin() + j);
						det.TSusNeighbour.erase(det.TSusNeighbour.begin() + j);
						det.TSuPhi.erase(det.TSuPhi.begin() + j);
						break;
					}
				}
			}
			if (det.TSusMul >= i)
				break;
		}
		
		//std::cout << "Su Done: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

		// Upstream YY1
		for (Int_t i = 0; i < NYuChannels; i++)
		{
			maxE = 0.;
			maxCh = -1;
			for (Int_t j = 0; j < NYuChannels; j++)
			{
				if (Yu[j] > maxE)
				{
					maxE = Yu[j];
					maxCh = j;
				}
			}

			if (maxE > 0.)
			{
				det.TYuMul++;
				det.TYuEnergy.push_back(Yu[maxCh]);
				if (gUseRaw)
					det.TYuADC.push_back(YuADC[maxCh]);
				det.TYuChannel.push_back(maxCh);
				det.TYuNeighbour.push_back(-1);
				det.TYuNo.push_back(int(maxCh / 16));
				det.TYuRing.push_back(maxCh % 16);
				// here
				rndm = fRandom.Rndm();
				theta = TMath::RadToDeg() * atan((geoM.YdInnerRadius * (16. - maxCh % 16 - rndm) + geoM.YdOuterRadius * (maxCh % 16 + rndm)) / 16. / geoM.YuDistance) + 180.;
				det.TYuTheta.push_back(theta);

				Yu[maxCh] = 0.;
				YuADC[maxCh] = 0;
			}
			else
				break;
		}

		// correct for charge sharing. Check if two neighbouring channels have a signal, then add them up.
		for (Int_t i = 0; i < det.TYuMul; i++)
		{
			if (det.TYuMul > i + 1)
			{
				for (Int_t j = i + 1; j < det.TYuMul; j++)
				{
					if (TMath::Abs(det.TYuChannel.at(i) - det.TYuChannel.at(j)) == 1 && det.TYuNo.at(i) - det.TYuNo.at(j) == 0.)
					{
						det.TYuEnergy.at(i) += det.TYuEnergy.at(j);
						det.TYuNeighbour.at(i) = det.TYuChannel.at(j);
						det.TYuMul--;
						det.TYuEnergy.erase(det.TYuEnergy.begin() + j);
						det.TYuChannel.erase(det.TYuChannel.begin() + j);
						det.TYuNeighbour.erase(det.TYuNeighbour.begin() + j);
						det.TYuNo.erase(det.TYuNo.begin() + j);
						det.TYuRing.erase(det.TYuRing.begin() + j);
						det.TYuTheta.erase(det.TYuTheta.begin() + j);
						break;
					}
				}
			}
			if (det.TYuMul >= i)
				break;
		}
		//std::cout << "Yu Done: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

		// IC
		/*
		maxE=0;
		maxCh = -1;
		for (int i =0; i< NICChannels;i++) {
			if (maxE<IC[i]){
				maxE=IC[i];
				maxCh = i;
			}
		}
		if(maxE>0.)
	*/
		for (int i = 0; i < NICChannels; i++)
		{
			if (ICADC[i] > 0)
			{
				// det.TICEnergy.push_back(maxE); //for filling the tree
				// det.TICChannel.push_back(maxCh);
				det.TICEnergy.push_back(ICEnergy[i]); // for filling the tree
				if (gUseRaw)
					det.TICADC.push_back(ICADC[i]);
				det.TICChannel.push_back(i);
				ICEnergy[i] = 0;
				ICADC[i] = 0;
			}
		}
		//std::cout << "End IC: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

		// SSB
		det.TSSBADC = SSBADC;
		det.TSSBEnergy = SSBEnergy;

		// Scintillator
		det.TScADC = ScADC;
		det.TScEnergy = ScEnergy;

		if (TrEnergy[0] > 0)
		{
			for (int i = 0; i < NTrChannels; i++)
			{
				det.TTrEnergy.push_back(TrEnergy[i]);
				if (gUseRaw)
					det.TTrADC.push_back(TrADC[i]);
				TrEnergy[i] = 0;
				TrADC[i] = 0;
			}
		}

		*pdet = det;
		//std::cout << "End Bank: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 
	} // last bank
	//std::cout << "End: CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 
}

//---------------------------------------------------------------------------------
void HandleBOR_Mesytec(int run, int gFileNumber, int time, IDet *&pdet, std::string ConfigFile)
{
	if (ConfigFile == "")
		printf("No configuration file specified!\n\n");
	if (!calPhys.isLoaded)
	{
		calPhys.Load(ConfigFile);
		calPhys.Print();
	}

	std::string CalibFile = calPhys.fileCalib; 
	if (CalibFile == "")
		printf("No calibration file specified!\n\n");
	if (!calMesy.isLoaded)
	{
		calMesy.Load(CalibFile);
		calMesy.Print();
	}

	if (!geoM.isLoaded)
		geoM.ReadGeometry(calPhys.fileGeometry.data());
	// ************************************************************************************

	treeFile->cd();
	// create a TTree
	if (gFileNumber == 0)
	{
		tree = new TTree("Iris", "iris data");
		tree->Branch("det", "IDet", &pdet, 32000, 99);
	}
	else
	{
		tree = (TTree *)treeFile->Get("Iris");
		tree->GetBranch("det")->SetAddress(&pdet);
	}

	if(!isMesyCalib)
		Calibrate_Mesytec(run);

	printf("Finished HandleBOR_Mesytec\n");
	//************************************************************************

}
void Calibrate_Mesytec(int run) {

	// Temporary variables for calibration
	Int_t Chan = -1;
	double a, b;
	//int g; // for ringwise calibration of CsI

	//************** Calibrate IC, not yet implemented! *********************************
	FILE *pFile;
	FILE *logFile;
	char lineBuff[256];

	int result = -999;

	// logfile
	logFile = fopen("treeIris.log", "w");

	//*************** Calibrate IC ********************************
	pFile = fopen(calMesy.fileIC.data(), "r");

	if (pFile == NULL || calMesy.boolIC == false)
	{
		// perror ("No file");
		fprintf(logFile, "No calibration file for IC. Skipping IC calibration.\n");
		printf("No calibration file for IC. Skipping IC calibration.\n");
		for (int i = 0; i < NICChannels; i++)
		{
			ICPed[i] = 0.;
			ICGain[i] = 1.;
		}
	}
	else if (fgets(lineBuff, sizeof(lineBuff), pFile) != NULL)
	{
		printf("Reading IC config file '%s'\n", calMesy.fileIC.data());
		for (int i = 0; i < NICChannels; i++)
		{
			if (fscanf(pFile, "%d%lf%lf", &Chan, &a, &b) == 3)
			{
				ICPed[Chan] = a;
				ICGain[Chan] = b;
				printf("ICPed %lf ICgain %lf\n", ICPed[Chan], ICGain[Chan]);
				if (Chan == 18)
				{
					ScPed = a;
					ScGain = b;
				}
				if (Chan == 21)
				{
					TrPed[0] = a;
					TrGain[0] = b;
				}
				if (Chan == 22)
				{
					TrPed[1] = a;
					TrGain[1] = b;
				}
				if (Chan == 23)
				{
					TrPed[2] = a;
					TrGain[2] = b;
				}
				if (Chan == 31)
				{
					SSBPed = a;
					SSBGain = b;
				}
			}
		}
		printf("ScPed %lf ScGain %lf\n", ScPed, ScGain);
		printf("TrPed[0] %lf TrGain[0] %lf\n", TrPed[0], TrGain[0]);
		printf("TrPed[1] %lf TrGain[1] %lf\n", TrPed[1], TrGain[1]);
		printf("TrPed[2] %lf TrGain[2] %lf\n", TrPed[2], TrGain[2]);
		printf("SSBPed %lf SSBGain %lf\n", SSBPed, SSBGain);
		fclose(pFile);
		printf("\n");
	}
	else
	{
		printf("Calibration file for IC exists but is empty. Skipping IC calibration.\n");
	}

	//*************** Calibrate TRIFIC ****************************
	pFile = fopen(calMesy.fileTr.data(), "r");

	if (pFile == NULL || calMesy.boolTr == false)
	{
		// perror ("No file");
		fprintf(logFile, "No calibration file for TRIFIC. Skipping TRIFIC calibration.\n");
		printf("No calibration file for TRIFIC. Skipping TRIFIC calibration.\n");
		for (int i = 0; i < NTrChannels; i++)
		{
			TrPed[i] = 0.;
			TrGain[i] = 1.;
		}
	}
	else if (fgets(lineBuff, sizeof(lineBuff), pFile) != NULL)
	{
		printf("Reading TRIFIC config file '%s'\n", calMesy.fileTr.data());
		for (int i = 0; i < 16; i++)
		{
			if (fscanf(pFile, "%d%lf%lf", &Chan, &a, &b) == 3)
			{
				TrPed[Chan] = a;
				TrGain[Chan] = b;
				printf("TrPed %lf Trgain %lf\n", TrPed[Chan], TrGain[Chan]);
			}
		}
		fclose(pFile);
		printf("\n");
	}
	else
	{
		printf("Calibration file for TRIFIC exists but is empty. Skipping TRIFIC calibration.\n");
	}
	//*****************************************************************

	//*************** Calibrate CsI1 ******************************

	result = calMesy.CalibrateCsI1(CsI1Ped, CsI1Gain);

	if (result == 1)
	{
		// perror ("No file");
		fprintf(logFile, "No calibration file for CsI1. Skipping CsI1 calibration.\n");
		printf("No calibration file for CsI1. Skipping CsI1 calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for CsI1 exists but is empty. Skipping CsI1 calibration.\n");
	}

	// ******************************************************************
	//
	// ******************** Calibrate CsI2 *****************************

	std::cout << "CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 
	result = calMesy.CalibrateCsI2(CsI2Ped, CsI2Gain);
	std::cout << "CsI2Ped.size: " << CsI2Ped.size() << "; CsI2Ped[0].size: " << CsI2Ped[0].size() << std::endl; 

	if (result == 1)
	{
		// perror ("No file");
		fprintf(logFile, "No calibration file for CsI2. Skipping CsI2 calibration.\n");
		printf("No calibration file for CsI2. Skipping CsI2 calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for CsI2 exists but is empty. Skipping CsI2 calibration.\n");
	}

	printf(" Reading CsI calibration parameters Done ....\n\n");
	//************************************************************************

	//**************** Calibrate Sd2 rings ****************************************
	if(usePeds)
		result = calMesy.CalibrateSd2r(Sd2rPed, Sd2rGain);
	else
		result = calMesy.CalibrateSd2r(Sd2rOffset, Sd2rGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Sd2 rings. Skipping Sd2r calibration.\n");
		printf("No calibration file for Sd2 rings. Skipping Sd2r calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Sd2 rings exists but is empty. Skipping Sd2r calibration.\n");
	}
	//************************************************************************

	//**************** Calibrate Sd2 sectors ****************************************
	if(usePeds)
		result = calMesy.CalibrateSd2s(Sd2sPed, Sd2sGain);
	else
		result = calMesy.CalibrateSd2s(Sd2sOffset, Sd2sGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Sd2 segments. Skipping Sd2s calibration.\n");
		printf("No calibration file for Sd2 segments. Skipping Sd2s calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Sd2 segments exists but is empty. Skipping Sd2s calibration.\n");
	}

	//************************************************************************

	//**************** Calibrate Sd1 rings ****************************************
	if(usePeds)
		result = calMesy.CalibrateSd1r(Sd1rPed, Sd1rGain);
	else
		result = calMesy.CalibrateSd1r(Sd1rOffset, Sd1rGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Sd1 rings. Skipping Sd1r calibration.\n");
		printf("No calibration file for Sd1 rings. Skipping Sd1r calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Sd2 rings exists but is empty. Skipping Sd2r calibration.\n");
	}
	//************************************************************************

	//**************** Calibrate Sd1 sectors ****************************************
	if(usePeds)
		result = calMesy.CalibrateSd1s(Sd1sPed, Sd1sGain);
	else
		result = calMesy.CalibrateSd1s(Sd1sOffset, Sd1sGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Sd1 segments. Skipping Sd1s calibration.\n");
		printf("No calibration file for Sd1 segments. Skipping Sd1s calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Sd1 segments exists but is empty. Skipping Sd1s calibration.\n");
	}
	//************************************************************************

	//**************** Calibrate Su rings ****************************************
	if(usePeds)
		result = calMesy.CalibrateSur(SurPed, SurGain);
	else
		result = calMesy.CalibrateSur(SurOffset, SurGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Su rings. Skipping Sur calibration.\n");
		printf("No calibration file for Su rings. Skipping Sur calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Su rings exists but is empty. Skipping Sur calibration.\n");
	}
	//************************************************************************

	//**************** Calibrate Su sectors ****************************************
	if(usePeds)
		result = calMesy.CalibrateSus(SusPed, SusGain);
	else
		result = calMesy.CalibrateSus(SusOffset, SusGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Su segments. Skipping Sus calibration.\n");
		printf("No calibration file for Su segments. Skipping Sus calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Su segments exists but is empty. Skipping Sus calibration.\n");
	}
	//************************************************************************

	//**************** Calibrate Yd ****************************************
	if(usePeds)
		result = calMesy.CalibrateYd(YdPedestal, YdGain);
	else
		result = calMesy.CalibrateYd(YdOffset, YdGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Yd. Skipping Yd calibration.\n");
		printf("No calibration file for Yd. Skipping Yd calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Yd segments exists but is empty. Skipping Yd calibration.\n");
	}
	//************************************************************************
	//**************** Calibrate Yu ****************************************
	if(usePeds)
		result = calMesy.CalibrateYu(YuPedestal, YuGain);
	else
		result = calMesy.CalibrateYu(YuOffset, YuGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Yu. Skipping Yu calibration.\n");
		printf("No calibration file for Yu. Skipping Yu calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Yu segments exists but is empty. Skipping Yu calibration.\n");
	}
	//************************************************************************

	//**************** Calibrate Zd horizontal strips ****************************************
	if(usePeds)
		result = calMesy.CalibrateZdy(ZdyPed, ZdyGain);
	else
		result = calMesy.CalibrateZdy(ZdyOffset, ZdyGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Zd horizontal strips. Skipping Zdy calibration.\n");
		printf("No calibration file for Zd horizontal strips. Skipping Zdy calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Zd horizontal strips exists but is empty. Skipping Zdy calibration.\n");
	}
	//************************************************************************

	//**************** Calibrate Zd vertical strips ****************************************
	if(usePeds)
		result = calMesy.CalibrateZdx(ZdxPed, ZdxGain);
	else
		result = calMesy.CalibrateZdx(ZdxOffset, ZdxGain);

	if (result == 1)
	{
		fprintf(logFile, "No calibration file for Zd vertical strips. Skipping Zdy calibration.\n");
		printf("No calibration file for Zd vertical strips. Skipping Zdy calibration.\n");
	}
	else if (result == 2)
	{
		printf("Calibration file for Zd vertical strips exists but is empty. Skipping Zdy calibration.\n");
	}

	//************************************************************************

	//**************** Apply time dependent correction to gains!  ****************************************
	pFile = fopen(calMesy.fileTCorrIC.data(), "r");

	int run_for_corr = 0;

	if (pFile == NULL || calMesy.boolTCorrIC == false)
	{
		fprintf(logFile, "No time dependent correction for IC Energy. Skipping time dependent IC correction.\n");
		printf("No time dependent correction for IC Energy. Skipping time dependent IC correction.\n");
		ICTCorrFactor = 1.;
	}
	else
	{
		printf("Reading config file '%s'\n", calMesy.fileTCorrIC.data());

		while (!feof(pFile))
		{
			if (fscanf(pFile, "%d%lf%lf", &Chan, &a, &b) == 3)
			{
				if (Chan == run)
				{
					run_for_corr = Chan;
					ICTCorrFactor = b;
				}
			}
		}
		fclose(pFile);

		if (run_for_corr == 0)
		{
			printf("Run %d not in list. No correction applied!\n", run);
		}
		else
		{
			printf("Run: %d\tIC Gain correction: %f\n\n", Chan, ICTCorrFactor);
			for (int i = 0; i < NICChannels; i++)
			{
				ICGain[i] *= 1 / ICTCorrFactor;
			}
		}
	}

	pFile = fopen(calMesy.fileTCorrSi.data(), "r");

	run_for_corr = 0;

	if (pFile == NULL || calMesy.boolTCorrSi == false)
	{
		fprintf(logFile, "No time dependent correction for Si Energy. Skipping time dependent Si correction.\n");
		printf("No time dependent correction for Si Energy. Skipping time dependent Si correction.\n");
		SiTCorrFactor = 1.;
	}
	else
	{
		printf("Reading config file '%s'\n", calMesy.fileTCorrSi.data());

		while (!feof(pFile))
		{
			if (fscanf(pFile, "%d%lf%lf", &Chan, &a, &b) == 3)
			{
				if (Chan == run)
				{
					run_for_corr = Chan;
					SiTCorrFactor = b;
				}
			}
		}
		fclose(pFile);
		if (run_for_corr == 0)
		{
			printf("Run %d not in list. No correction applied!\n", run);
		}
		else
		{
			printf("Run: %d\tSi Gain correction: %f\n", run_for_corr, SiTCorrFactor);
			for (int i = 0; i < NCsIChannels; i++)
			{
				for (int j = 0; j < NCsI1Group; j++)
				{
					CsI1Gain[j][i] *= 1 / SiTCorrFactor;
				}
				for (int j = 0; j < NCsI2Group; j++)
				{
					CsI2Gain[j][i] *= 1 / SiTCorrFactor;
				}
			}
			for (int i = 0; i < NSd1rChannels; i++)
			{
				Sd1rGain[i] *= 1 / SiTCorrFactor;
			}
			for (int i = 0; i < NSd1sChannels; i++)
			{
				Sd1sGain[i] *= 1 / SiTCorrFactor;
			}
			for (int i = 0; i < NSd2rChannels; i++)
			{
				Sd2rGain[i] *= 1 / SiTCorrFactor;
			}
			for (int i = 0; i < NSd2sChannels; i++)
			{
				Sd2sGain[i] *= 1 / SiTCorrFactor;
			}
			for (int i = 0; i < NSurChannels; i++)
			{
				SurGain[i] *= 1 / SiTCorrFactor;
			}
			for (int i = 0; i < NSusChannels; i++)
			{
				SusGain[i] *= 1 / SiTCorrFactor;
			}
			for (int i = 0; i < NYdChannels; i++)
			{
				YdGain[i] *= 1 / SiTCorrFactor;
			}
			for (int i = 0; i < NYuChannels; i++)
			{
				YuGain[i] *= 1 / SiTCorrFactor;
			}
			printf("Applied correction to detector gains.\n\n");
		}
	}

	isMesyCalib = true;
}

void HandleEOR_Mesytec(int run, int time)
{
	printf(" in Mesytec EOR\n");
}
