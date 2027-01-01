// from matohero src/nu2api/nuwin32/d3dCalls.cpp
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/d3dCalls.h"
#include "nu2api/nucore/pcdisplay.h"

UINT pc_adapter_count;
int pc_gpu_detected;
PCGPURECORD *pc_gpu_record;
UINT pc_vendor_id = 0xffffffff;

UINT pc_device_id = 0xffffffff;

/* The NVIDIA device table: PCI device id, unknown_04, two names; the rows of -1 end it. */
PCGPURECORD pc_gpu_table[269] = {
    {32, 0, "RIVA TNT", "RIVA TNT"},
    {40, 0, "RIVA TNT2/TNT2 Pro", "RIVA TNT2/TNT2 Pro"},
    {41, 0, "RIVA TNT2 Ultra", "RIVA TNT2 Ultra"},
    {44, 0, "Vanta/Vanta LT", "Vanta/Vanta LT"},
    {45, 0, "RIVA TNT2 Model 64/Model 64 Pro", "RIVA TNT2 Model 64/Model 64 Pro"},
    {160, 0, "Aladdin TNT2", "Aladdin TNT2"},
    {256, 0, "GeForce 256", "GeForce 256"},
    {257, 0, "GeForce DDR", "GeForce DDR"},
    {272, 0, "GeForce2 MX/MX 400", "GeForce2 MX/MX 400"},
    {273, 0, "GeForce2 MX 100/200", "GeForce2 MX 100/200"},
    {416, 0, "GeForce2 Integrated GPU", "GeForce2 Integrated GPU"},
    {336, 0, "GeForce2 GTS/GeForce2 Pro", "GeForce2 GTS/GeForce2 Pro"},
    {337, 0, "GeForce2 Ti", "GeForce2 Ti"},
    {338, 0, "GeForce2 Ultra", "GeForce2 Ultra"},
    {259, 0, "Quadro", "Quadro"},
    {339, 0, "Quadro2 Pro", "Quadro2 Pro"},
    {275, 0, "Quadro2 MXR/EX/Go", "Quadro2 MXR/EX/Go"},
    {274, 0, "GeForce2 Go", "GeForce2 Go"},
    {368, 0, "GeForce4 MX 460", "GeForce4 MX 460"},
    {369, 0, "GeForce4 MX 440", "GeForce4 MX 440"},
    {370, 0, "GeForce4 MX 420", "GeForce4 MX 420"},
    {371, 0, "GeForce4 MX 440-SE", "GeForce4 MX 440-SE"},
    {385, 0, "GeForce4 MX 440 with AGP8X", "GeForce4 MX 440 with AGP8X"},
    {386, 0, "GeForce4 MX 440SE with AGP8X", "GeForce4 MX 440SE with AGP8X"},
    {387, 0, "GeForce4 MX 420 with AGP8X", "GeForce4 MX 420 with AGP8X"},
    {496, 0, "GeForce4 MX Integrated GPU", "GeForce4 MX Integrated GPU"},
    {395, 0, "Quadro4 380 XGL", "Quadro4 380 XGL"},
    {376, 0, "Quadro4 550 XGL", "Quadro4 550 XGL"},
    {392, 0, "Quadro4 580 XGL", "Quadro4 580 XGL"},
    {378, 0, "Quadro NVS", "Quadro NVS"},
    {394, 0, "Quadro NVS with AGP8X", "Quadro NVS with AGP8X"},
    {396, 0, "Quadro NVS 50 PCI", "Quadro NVS 50 PCI"},
    {357, 0, "NVIDIA Quadro NVS 285", "NVIDIA Quadro NVS 285"},
    {512, 0, "GeForce3", "GeForce3"},
    {513, 0, "GeForce3 Ti 200", "GeForce3 Ti 200"},
    {514, 0, "GeForce3 Ti 500", "GeForce3 Ti 500"},
    {515, 0, "Quadro DCC", "Quadro DCC"},
    {594, 0, "NV25", "NV25"},
    {595, 0, "GeForce4 Ti 4200", "GeForce4 Ti 4200"},
    {640, 0, "GeForce4 Ti 4800", "GeForce4 Ti 4800"},
    {641, 0, "GeForce4 Ti 4200 with AGP8X", "GeForce4 Ti 4200 with AGP8X"},
    {642, 0, "GeForce4 Ti 4800 SE", "GeForce4 Ti 4800 SE"},
    {592, 0, "GeForce4 Ti 4600", "GeForce4 Ti 4600"},
    {593, 0, "GeForce4 Ti 4400", "GeForce4 Ti 4400"},
    {600, 0, "Quadro4 900 XGL", "Quadro4 900 XGL"},
    {601, 0, "Quadro4 750 XGL", "Quadro4 750 XGL"},
    {603, 0, "Quadro4 700 XGL", "Quadro4 700 XGL"},
    {648, 0, "Quadro4 980 XGL", "Quadro4 980 XGL"},
    {649, 0, "Quadro4 780 XGL", "Quadro4 780 XGL"},
    {769, 3, "GeForce FX 5800 Ultra", "GeForce FX 5800 Ultra"},
    {770, 3, "GeForce FX 5800", "GeForce FX 5800"},
    {776, 3, "Quadro FX 2000", "Quadro FX 2000"},
    {777, 3, "Quadro FX 1000", "Quadro FX 1000"},
    {778, 3, "ICE FX 2000", "ICE FX 2000"},
    {785, 3, "GeForce FX 5600 Ultra", "GeForce FX 5600 Ultra"},
    {786, 1, "GeForce FX 5600", "GeForce FX 5600"},
    {787, 1, "NV31", "NV31"},
    {788, 1, "GeForce FX 5600SE", "GeForce FX 5600SE"},
    {801, 1, "GeForce FX 5200 Ultra", "GeForce FX 5200 Ultra"},
    {802, 1, "GeForce FX 5200", "GeForce FX 5200"},
    {803, 1, "GeForce FX 5200LE", "GeForce FX 5200LE"},
    {833, 3, "GeForce FX 5700 Ultra", "GeForce FX 5700 Ultra"},
    {834, 3, "GeForce FX 5700", "GeForce FX 5700"},
    {835, 1, "GeForce FX 5700LE", "GeForce FX 5700LE"},
    {836, 1, "GeForce FX 5700VE", "GeForce FX 5700VE"},
    {837, 3, "NV36", "NV36"},
    {839, 3, "GeForce FX Go5700", "GeForce FX Go5700"},
    {840, 3, "GeForce FX Go5700", "GeForce FX Go5700"},
    {841, 3, "NV36M Pro", "NV36M Pro"},
    {843, 3, "NV36MAP", "NV36MAP"},
    {847, 3, "NV36GL", "NV36GL"},
    {810, 3, "NV34GL", "NV34GL"},
    {815, 3, "NV34GL", "NV34GL"},
    {816, 3, "GeForce FX 5900 Ultra", "GeForce FX 5900 Ultra"},
    {817, 3, "GeForce FX 5900", "GeForce FX 5900"},
    {818, 3, "GeForce FX 5900XT", "GeForce FX 5900XT"},
    {819, 3, "GeForce FX 5950 Ultra", "GeForce FX 5950 Ultra"},
    {818, 3, "GeForce FX 5900ZT", "GeForce FX 5900ZT"},
    {811, 3, "Quadro FX 500", "Quadro FX 500"},
    {815, 3, "Quadro FX 700", "Quadro FX 700"},
    {809, 3, "NV34MAP", "NV34MAP"},
    {824, 3, "Quadro FX 3000", "Quadro FX 3000"},
    {372, 0, "GeForce4 440 Go", "GeForce4 440 Go"},
    {373, 0, "GeForce4 420 Go", "GeForce4 420 Go"},
    {374, 0, "GeForce4 420 Go 32M", "GeForce4 420 Go 32M"},
    {375, 0, "GeForce4 460 Go", "GeForce4 460 Go"},
    {377, 0, "GeForce4 440 Go 64M", "GeForce4 440 Go 64M"},
    {381, 0, "GeForce4 410 Go 16M", "GeForce4 410 Go 16M"},
    {389, 0, "GeForce4 MX 4000", "GeForce4 MX 4000"},
    {390, 0, "GeForce4 448 Go", "GeForce4 448 Go"},
    {391, 0, "GeForce4 488 Go", "GeForce4 488 Go"},
    {397, 0, "GeForce4 448 Go", "GeForce4 448 Go"},
    {646, 0, "GeForce4 4200 Go", "GeForce4 4200 Go"},
    {380, 0, "Quadro4 500 GoGL", "Quadro4 500 GoGL"},
    {652, 0, "Quadro4 700 GoGL", "Quadro4 700 GoGL"},
    {794, 1, "GeForce FX Go5600", "GeForce FX Go5600"},
    {795, 1, "GeForce FX Go5650", "GeForce FX Go5650"},
    {804, 1, "GeForce FX Go5200", "GeForce FX Go5200"},
    {805, 1, "GeForce FX Go5250", "GeForce FX Go5250"},
    {806, 1, "GeForce FX 5500", "GeForce FX 5500"},
    {807, 1, "GeForce FX 5100", "GeForce FX 5100"},
    {808, 1, "GeForce FX Go5200 32M/64M", "GeForce FX Go5200 32M/64M"},
    {812, 1, "GeForce FX Go53xx", "GeForce FX Go53xx"},
    {813, 1, "GeForce FX Go5100", "GeForce FX Go5100"},
    {796, 1, "Quadro FX Go700", "Quadro FX Go700"},
    {844, 1, "Quadro FX Go1000", "Quadro FX Go1000"},
    {846, 1, "Quadro FX 1100", "Quadro FX 1100"},
    {790, 3, "NV31M", "NV31M"},
    {791, 3, "NV31M Pro", "NV31M Pro"},
    {797, 3, "NV31GLM", "NV31GLM"},
    {798, 3, "NV31GLM Pro", "NV31GLM Pro"},
    {799, 3, "NV31GLM Pro", "NV31GLM Pro"},
    {334, 1, "NVIDIA Quadro FX 540", "NVIDIA Quadro FX 540"},
    {78, 3, "NVIDIA Quadro FX 4000", "NVIDIA Quadro FX 4000"},
    {204, 3, "NVIDIA Quadro FX Go1400", "NVIDIA Quadro FX Go1400"},
    {205, 3, "NVIDIA Quadro FX 1400", "NVIDIA Quadro FX 1400"},
    {206, 3, "NVIDIA Quadro FX 3450/4000 SDI", "NVIDIA Quadro FX 3450/4000 SDI"},
    {248, 3, "NVIDIA Quadro FX 3400/4400", "NVIDIA Quadro FX 3400/4400"},
    {250, 3, "NVIDIA GeForce PCX 5750", "NVIDIA GeForce PCX 5750"},
    {251, 3, "NVIDIA GeForce PCX 5900", "NVIDIA GeForce PCX 5900"},
    {252, 1, "NVIDIA GeForce PCX 5300", "NVIDIA GeForce PCX 5300"},
    {253, 3, "NVIDIA Quadro PCI-E Series", "NVIDIA Quadro PCI-E Series"},
    {254, 1, "NVIDIA Quadro FX 1300", "NVIDIA Quadro FX 1300"},
    {255, 3, "NVIDIA GeForce PCX 4300", "NVIDIA GeForce PCX 4300"},
    {240, 67, "NVIDIA GeForce 6800 Ultra", "NVIDIA GeForce 6800 Ultra"},
    {64, 67, "NVIDIA GeForce 6800 Ultra", "NVIDIA GeForce 6800 Ultra"},
    {528, 67, "NVIDIA GeForce 6800", "NVIDIA GeForce 6800"},
    {529, 67, "NVIDIA GeForce 6800", "NVIDIA GeForce 6800"},
    {530, 67, "NVIDIA GeForce 6800 LE", "NVIDIA GeForce 6800 LE"},
    {533, 67, "NVIDIA GeForce 6800 GT", "NVIDIA GeForce 6800 GT"},
    {65, 67, "NVIDIA GeForce 6800", "NVIDIA GeForce 6800"},
    {66, 67, "NVIDIA GeForce 6800 LE", "NVIDIA GeForce 6800 LE"},
    {67, 67, "NVIDIA NV40", "NVIDIA GeForce 6800 LE"},
    {69, 67, "NVIDIA GeForce 6800 GT", "NVIDIA GeForce 6800 GT"},
    {73, 67, "NVIDIA NV40GL", "NVIDIA GeForce 6800 LE"},
    {192, 67, "NVIDIA GeForce 6800 ", "NVIDIA GeForce 6800 "},
    {193, 67, "NVIDIA GeForce 6800 ", "NVIDIA GeForce 6800 "},
    {194, 67, "NVIDIA GeForce 6800 LE", "NVIDIA GeForce 6800 LE"},
    {320, 67, "NVIDIA GeForce 6600 GT", "NVIDIA GeForce 6600 GT"},
    {321, 67, "NVIDIA GeForce 6600", "NVIDIA GeForce 6600"},
    {322, 67, "NVIDIA GeForce 6600 LE", "NVIDIA GeForce 6600 LE"},
    {323, 67, "NVIDIA NV43", "NVIDIA NV43"},
    {325, 67, "NVIDIA GeForce 6610 XL", "NVIDIA GeForce 6610 XL"},
    {331, 67, "NVIDIA NV43", "NVIDIA NV43"},
    {332, 67, "NVIDIA NV43GL", "NVIDIA NV43GL"},
    {333, 67, "NVIDIA NV43GL", "NVIDIA NV43GL"},
    {335, 67, "NVIDIA GeForce 6200", "NVIDIA GeForce 6200"},
    {241, 67, "NVIDIA GeForce 6600 GT ", "NVIDIA GeForce 6600 GT "},
    {242, 67, "NVIDIA GeForce 6600 ", "NVIDIA GeForce 6600 "},
    {242, 67, "NVIDIA GeForce 6200 ", "NVIDIA GeForce 6600 "},
    {249, 67, "NVIDIA GeForce 6800 Series GPU", "NVIDIA GeForce 6800 Series GPU"},
    {201, 67, "NVIDIA GeForce Go 6800 Ultra", "NVIDIA GeForce Go 6800 Ultra"},
    {200, 67, "NVIDIA GeForce Go 6800", "NVIDIA GeForce Go 6800"},
    {324, 67, "NVIDIA GeForce Go 6600", "NVIDIA GeForce Go 6600"},
    {326, 67, "NVIDIA GeForce Go 6600 TE", "NVIDIA GeForce Go 6600 TE"},
    {327, 67, "NVIDIA GeForce Go 6200 TE", "NVIDIA GeForce Go 6200 TE"},
    {328, 67, "NVIDIA GeForce Go 6600", "NVIDIA GeForce Go 6600"},
    {329, 67, "NVIDIA GeForce Go 6200 TE", "NVIDIA GeForce Go 6200 TE"},
    {352, 67, "NVIDIA GeForce Go 6200", "NVIDIA GeForce Go 6200"},
    {353, 67, "NVIDIA GeForce 6200 TurboCache(TM)", "NVIDIA GeForce 6200 TurboCache(TM)"},
    {354, 67, "NVIDIA GeForce 6200 TurboCache(TM)", "NVIDIA GeForce 6200 TurboCache(TM)"},
    {355, 67, "NV44", "NV44"},
    {356, 67, "NVIDIA GeForce Go 6290", "NVIDIA GeForce Go 6200"},
    {358, 67, "NVIDIA GeForce Go 6400", "NVIDIA GeForce Go 6400"},
    {359, 67, "NVIDIA GeForce Go 6200", "NVIDIA GeForce Go 6200"},
    {360, 67, "NVIDIA GeForce Go 6400", "NVIDIA GeForce Go 6400"},
    {544, 67, "NV44", "NV44"},
    {545, 67, "GeForce 6200", "GeForce 6200"},
    {546, 67, "NV44", "NV44"},
    {552, 67, "NV44M", "NV44M"},
    {361, 67, "NV44M", "NV44M"},
    {362, 67, "NV44GLM", "NV44GLM"},
    {363, 67, "NV44GLM", "NV44GLM"},
    {364, 67, "NV44GLM", "NV44GLM"},
    {365, 67, "NV44GLM", "NV44GLM"},
    {366, 67, "NV44GL", "NV44GL"},
    {367, 67, "NV44GLM", "NV44GLM"},
    {248, 67, "NVIDIA Other", "NVIDIA Other"},
    {248, 67, "NVIDIA Other", "NVIDIA Other"},
    {249, 67, "NVIDIA Other", "NVIDIA Other"},
    {249, 67, "NVIDIA Other", "NVIDIA Other"},
    {288, 67, "NVIDIA Other", "NVIDIA Other"},
    {289, 67, "NVIDIA Other", "NVIDIA Other"},
    {290, 67, "NVIDIA Other", "NVIDIA Other"},
    {291, 67, "NVIDIA Other", "NVIDIA Other"},
    {292, 67, "NVIDIA Other", "NVIDIA Other"},
    {293, 67, "NVIDIA Other", "NVIDIA Other"},
    {294, 67, "NVIDIA Other", "NVIDIA Other"},
    {295, 67, "NVIDIA Other", "NVIDIA Other"},
    {296, 67, "NVIDIA Other", "NVIDIA Other"},
    {297, 67, "NVIDIA Other", "NVIDIA Other"},
    {298, 67, "NVIDIA Other", "NVIDIA Other"},
    {299, 67, "NVIDIA Other", "NVIDIA Other"},
    {300, 67, "NVIDIA Other", "NVIDIA Other"},
    {301, 67, "NVIDIA Other", "NVIDIA Other"},
    {302, 67, "NVIDIA Other", "NVIDIA Other"},
    {303, 67, "NVIDIA Other", "NVIDIA Other"},
    {144, 67, "NVIDIA Other", "NVIDIA Other"},
    {145, 67, "NVIDIA Other", "NVIDIA Other"},
    {146, 67, "NVIDIA Other", "NVIDIA Other"},
    {147, 67, "NVIDIA Other", "NVIDIA Other"},
    {148, 67, "NVIDIA Other", "NVIDIA Other"},
    {149, 67, "NVIDIA Other", "NVIDIA Other"},
    {150, 67, "NVIDIA Other", "NVIDIA Other"},
    {151, 67, "NVIDIA Other", "NVIDIA Other"},
    {152, 67, "NVIDIA Other", "NVIDIA Other"},
    {153, 67, "NVIDIA Other", "NVIDIA Other"},
    {156, 67, "NVIDIA Other", "NVIDIA Other"},
    {157, 67, "NVIDIA Other", "NVIDIA Other"},
    {158, 67, "NVIDIA Other", "NVIDIA Other"},
    {159, 67, "NVIDIA Other", "NVIDIA Other"},
    {400, 67, "NVIDIA Other", "NVIDIA Other"},
    {401, 67, "NVIDIA Other", "NVIDIA Other"},
    {402, 67, "NVIDIA Other", "NVIDIA Other"},
    {403, 67, "NVIDIA Other", "NVIDIA Other"},
    {404, 67, "NVIDIA Other", "NVIDIA Other"},
    {413, 67, "NVIDIA Other", "NVIDIA Other"},
    {414, 67, "NVIDIA Other", "NVIDIA Other"},
    {415, 67, "NVIDIA Other", "NVIDIA Other"},
    {656, 67, "NVIDIA Other", "NVIDIA Other"},
    {657, 67, "NVIDIA Other", "NVIDIA Other"},
    {658, 67, "NVIDIA Other", "NVIDIA Other"},
    {659, 67, "NVIDIA Other", "NVIDIA Other"},
    {660, 67, "NVIDIA Other", "NVIDIA Other"},
    {669, 67, "NVIDIA Other", "NVIDIA Other"},
    {670, 67, "NVIDIA Other", "NVIDIA Other"},
    {671, 67, "NVIDIA Other", "NVIDIA Other"},
    {912, 67, "NVIDIA Other", "NVIDIA Other"},
    {913, 67, "NVIDIA Other", "NVIDIA Other"},
    {914, 67, "NVIDIA Other", "NVIDIA Other"},
    {915, 67, "NVIDIA Other", "NVIDIA Other"},
    {916, 67, "NVIDIA Other", "NVIDIA Other"},
    {925, 67, "NVIDIA Other", "NVIDIA Other"},
    {926, 67, "NVIDIA Other", "NVIDIA Other"},
    {927, 67, "NVIDIA Other", "NVIDIA Other"},
    {464, 3, "NVIDIA Other", "NVIDIA Other"},
    {465, 3, "NVIDIA Other", "NVIDIA Other"},
    {466, 3, "NVIDIA Other", "NVIDIA Other"},
    {467, 3, "NVIDIA Other", "NVIDIA Other"},
    {468, 3, "NVIDIA Other", "NVIDIA Other"},
    {469, 3, "NVIDIA Other", "NVIDIA Other"},
    {470, 3, "NVIDIA Other", "NVIDIA Other"},
    {471, 3, "NVIDIA Other", "NVIDIA Other"},
    {472, 3, "NVIDIA Other", "NVIDIA Other"},
    {473, 3, "NVIDIA Other", "NVIDIA Other"},
    {474, 3, "NVIDIA Other", "NVIDIA Other"},
    {475, 3, "NVIDIA Other", "NVIDIA Other"},
    {476, 3, "NVIDIA Other", "NVIDIA Other"},
    {477, 3, "NVIDIA Other", "NVIDIA Other"},
    {478, 3, "NVIDIA Other", "NVIDIA Other"},
    {479, 3, "NVIDIA Other", "NVIDIA Other"},
    {576, 3, "NVIDIA Other", "NVIDIA Other"},
    {577, 3, "NVIDIA Other", "NVIDIA Other"},
    {578, 3, "NVIDIA Other", "NVIDIA Other"},
    {579, 3, "NVIDIA Other", "NVIDIA Other"},
    {580, 3, "NVIDIA Other", "NVIDIA Other"},
    {581, 3, "NVIDIA Other", "NVIDIA Other"},
    {582, 3, "NVIDIA Other", "NVIDIA Other"},
    {583, 3, "NVIDIA Other", "NVIDIA Other"},
    {584, 3, "NVIDIA Other", "NVIDIA Other"},
    {585, 3, "NVIDIA Other", "NVIDIA Other"},
    {586, 3, "NVIDIA Other", "NVIDIA Other"},
    {587, 3, "NVIDIA Other", "NVIDIA Other"},
    {588, 3, "NVIDIA Other", "NVIDIA Other"},
    {589, 3, "NVIDIA Other", "NVIDIA Other"},
    {590, 3, "NVIDIA Other", "NVIDIA Other"},
    {591, 3, "NVIDIA Other", "NVIDIA Other"},
    {-1, 67, "NVIDIA NEW", "NVIDIA NEW"},
    {-1, 67, "NVIDIA NEW", "NVIDIA NEW"},
};

/* Looks the adapter up: for an NVIDIA one (vendor 0x10de) finds its record in the table by
 * device id, or the table's default one. */
int PCDetectGpuVendor(void) {
    UINT adapter;
    D3DADAPTER_IDENTIFIER9 adapterId;
    int hr;
    int k;
    PCGPURECORD *record;
    record = NULL;
    hr = 0;
    pc_gpu_detected = 1;
    pc_adapter_count = pc_display.d3d->GetAdapterCount();
    if (pc_adapter_count > 0) {
        adapter = 0;
        hr = pc_display.d3d->GetAdapterIdentifier(adapter, 0, &adapterId);
        if (hr >= 0) {
            pc_vendor_id = adapterId.VendorId;
            pc_device_id = adapterId.DeviceId;
            if (pc_vendor_id == 0x10de && pc_device_id != 0xffffffff) {
                k = 0;
                while (pc_gpu_table[k].device_id != 0xffffffff && !record) {
                    if (pc_gpu_table[k].device_id == pc_device_id) {
                        record = &pc_gpu_table[k];
                    }
                    k++;
                }
                if (!record) {
                    record = &pc_gpu_table[268];
                }
            }
        }
    }
    pc_gpu_record = record;
    return hr;
}

/* The card's record. */
extern "C" PCGPURECORD *PCGetGpuRecord(void) {
    if (!pc_gpu_detected) {
        PCDetectGpuVendor();
    }
    return pc_gpu_record;
}

extern "C" UINT PCGetAdapterVendorId(void) {
    if (!pc_gpu_detected) {
        PCDetectGpuVendor();
    }
    return pc_vendor_id;
}

extern "C" UINT PCGetAdapterDeviceId(void) {
    if (!pc_gpu_detected) {
        PCDetectGpuVendor();
    }
    return pc_device_id;
}
