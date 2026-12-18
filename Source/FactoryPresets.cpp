#include "FactoryPresets.h"
namespace LaPautaPresets {
static const Preset presets[] = {
 {"Voz natural",-34.0f,5500.0f,5.0f,100.0f,0.0f,0},
 {"Voz suave",-40.0f,6000.0f,7.0f,130.0f,0.0f,0},
 {"Voz brillante",-38.0f,7200.0f,8.0f,110.0f,0.0f,0},
 {"Voz femenina",-36.0f,7800.0f,7.0f,120.0f,0.0f,0},
 {"Voz masculina",-35.0f,5200.0f,7.0f,120.0f,0.0f,0},
 {"Rap / Dembow",-42.0f,6500.0f,10.0f,75.0f,0.0f,0},
 {"S fuerte",-46.0f,6200.0f,13.0f,85.0f,0.0f,0},
 {"Podcast",-38.0f,5800.0f,6.0f,160.0f,0.0f,1},
 {"Locución",-40.0f,6400.0f,8.0f,180.0f,0.0f,1},
 {"Voz comprimida",-44.0f,7000.0f,9.0f,150.0f,0.0f,0},
 {"Doblajes",-42.0f,5600.0f,9.0f,140.0f,0.0f,0},
 {"Master suave",-32.0f,8500.0f,3.0f,220.0f,0.0f,1}
};
const Preset* getPresets(int& count) { count=(int)(sizeof(presets)/sizeof(presets[0])); return presets; }
void applyPreset(juce::AudioProcessorValueTreeState& s,int i) {
 int n=0; auto* p=getPresets(n); if(i<0||i>=n)return;
 auto set=[&](const char* id,float v){ if(auto* x=s.getParameter(id)) x->setValueNotifyingHost(x->convertTo0to1(v)); };
 set("threshold",p[i].threshold); set("frequency",p[i].frequency); set("depth",p[i].attenuation); set("release",p[i].release); set("output",p[i].output); set("mode",(float)p[i].mode);
}
}
