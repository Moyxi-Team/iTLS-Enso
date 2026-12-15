/*
	iTLS-Enso v3.2 by SKGleba
	All Rights Reserved
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <psp2/kernel/processmgr.h>
#include <psp2/ctrl.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/vshbridge.h>
#include <psp2/power.h>
#include "graphics.h"

#define printf psvDebugScreenPrintf

const char* new_modules[5] = { "vs0:/data/external/itls/ScePsp2Compat.suprx" , "vs0:/data/external/itls/libhttp.suprx" , "vs0:/data/external/itls/libssl.suprx", "vs0:/data/external/itls/old_dns_fix.suprx", "vs0:/data/external/itls/np_commerce2.suprx" };
char mmit[][512] = {" -> 安装完整 iTLS 包"," -> 安装 iTLS 插件"," -> 安装 iTLS 兼容模块（网页浏览器）"," -> 安装 iTLS http 与 ssl 模块（应用内）"," -> 安装 iTLS CA 证书"," -> 退出"};
char mmut[][512] = {" -> 卸载完整 iTLS 包"," -> 卸载 iTLS 插件"," -> 卸载 iTLS 兼容模块（网页浏览器）"," -> 卸载 iTLS http 与 ssl 模块（应用内）"," -> 卸载 iTLS CA 证书"," -> 退出"};

int optct = 6;

int sel = 0;
int i;
int shode = 0;
char cfg[5] = {0, 0, 0, 0, 0};

int ex(const char *fname) {
    FILE *file;
    if ((file = fopen(fname, "r")))
    {
        fclose(file);
        return 1;
    }
    return 0;
}

void riex(const char *fname) {
	if (ex(fname))
    	sceIoRemove(fname);
}

int fap(const char *from, const char *to) {
	long psz;
	FILE *fp = fopen(from,"rb");
	fseek(fp, 0, SEEK_END);
	psz = ftell(fp);
	rewind(fp);
	char* pbf = (char*) malloc(sizeof(char) * psz);
	fread(pbf, sizeof(char), (size_t)psz, fp);
	FILE *pFile = fopen(to, "ab");
	for (int i = 0; i < psz; ++i) {
			fputc(pbf[i], pFile);
	}
	fclose(fp);
	fclose(pFile);
	return 1;
}

int fcp(const char *from, const char *to) {
	SceUID fd = sceIoOpen(to, SCE_O_WRONLY | SCE_O_TRUNC | SCE_O_CREAT, 6);
	sceIoClose(fd);
	int ret = fap(from, to);
	return ret;
}

void smenu(){
	psvDebugScreenClear(COLOR_BLACK);
	psvDebugScreenSetFgColor(COLOR_CYAN);
	printf("                      iTLS-Enso 3.2.1\n");
	printf("                        简体中文版\n");
	printf("                       By SKGleba\n");
	psvDebugScreenSetFgColor(COLOR_RED);
	for(i = 0; i < optct; i++){
		if(sel==i){
			psvDebugScreenSetFgColor(COLOR_GREEN);
		}
		printf("%s\n", (cfg[i] == 0) ? mmit[i] : mmut[i]);
		psvDebugScreenSetFgColor(COLOR_RED);
	}
	psvDebugScreenSetFgColor(COLOR_GREEN);
}

void installPluginC() {
	long psz;
	FILE* fp = fopen("ur0:tai/config.txt", "rb");
	fseek(fp, 0, SEEK_END);
	psz = ftell(fp);
	rewind(fp);
	char* pbf = (char*)malloc(sizeof(char) * psz);
	fread(pbf, sizeof(char), (size_t)psz, fp);
	fclose(fp);
	sceIoRename("ur0:tai/config.txt", "ur0:tai/config_preitls.txt");

	FILE* pFile = fopen("ur0:tai/config.txt", "wb");
	char* pkx = strstr(pbf, "# ITLS\n");
	char* pzx = strstr(pbf, "ur0:tai/itls.skprx\n");
	if (!pkx || !pzx) {
		const char* patch1 =
			"# ITLS\n*KERNEL\nur0:tai/itls.skprx\n\n";
		fwrite(patch1, 1, strlen(patch1), pFile);
	}

	fwrite(pbf, 1, psz, pFile);
	fclose(pFile);
	free(pbf);
}

void installPlugin(int ior) {
	if (cfg[1] == ior || ior == 69) {
		if (cfg[1]) {
			printf("正在移除 iTLS 插件... \n");
			riex("ur0:tai/itls.skprx");
		} else {
			printf("正在安装 iTLS 插件... \n");
			fcp("app0:kernel.skprx", "ur0:tai/itls.skprx");
			riex("ux0:tai/config_preitls.txt");
			riex("ur0:tai/config_preitls.txt");
			installPluginC();
		}
	}
}

void installCompat(int ior) {
	riex("vs0:/data/external/webcore/ScePsp2Compat.supr0");
	if (cfg[2] == ior || ior == 69) {
		if (cfg[2]) {
			printf("正在移除 iTLS 兼容模块... \n");
			riex("vs0:/data/external/itls/ScePsp2Compat.suprx");
		} else {
			printf("正在安装 iTLS 兼容模块... \n");
			fcp("app0:compat.suprx", "vs0:/data/external/itls/ScePsp2Compat.suprx");
		}
	}
}

void installDnsFix(int ior) {
	if (cfg[3] == ior || ior == 69) {
		if (cfg[3]) {
			printf("正在移除 3.60 DNS 修复... \n");
			riex("vs0:/data/external/itls/old_dns_fix.suprx");
			riex("vs0:/data/external/itls/np_commerce2.suprx");
		} else {
			printf("正在安装 3.60 DNS 修复... \n");
			fcp("app0:dnsfix.suprx", "vs0:/data/external/itls/old_dns_fix.suprx");
			fcp("app0:comm2.suprx", "vs0:/data/external/itls/np_commerce2.suprx");
		}
	}
}

void installIapp(int ior) {
	riex("vs0:sys/external/libhttp.supr0");
	SceKernelFwInfo fwinfo;
	fwinfo.size = sizeof(SceKernelFwInfo);
	_vshSblGetSystemSwVersion(&fwinfo);
	if (cfg[3] == ior || ior == 69) {
		if (cfg[3]) {
			printf("正在移除 iTLS http 与 ssl 模块... \n");
			riex("vs0:/data/external/itls/libhttp.suprx");
			riex("vs0:/data/external/itls/libssl.suprx");
			if (fwinfo.version == 0x03600000)
				installDnsFix(ior);
		} else {
			printf("正在安装 iTLS http 与 ssl 模块... \n");
			fcp("app0:lhttp.suprx", "vs0:/data/external/itls/libhttp.suprx");
			fcp("app0:lssl.suprx", "vs0:/data/external/itls/libssl.suprx");
			if (fwinfo.version == 0x03600000)
				installDnsFix(ior);
		}
	}
}
	
void installCerts(int ior) {
	if (cfg[4] == ior || ior == 69) {
		if (cfg[4]) {
			printf("正在移除 iTLS CA 证书... \n");
			riex("vs0:/data/external/cert/CA_LIST.cer");
			sceIoRename("vs0:/data/external/cert/CA_LIST.cer_old", "vs0:/data/external/cert/CA_LIST.cer");
		} else {
			printf("正在添加 iTLS CA 证书... \n");
			sceIoRename("vs0:/data/external/cert/CA_LIST.cer", "vs0:/data/external/cert/CA_LIST.cer_old");
			fcp("app0:certs.cer", "vs0:/data/external/cert/CA_LIST.cer");
		}
	}
}

int work(void){
	if (sel == 5)
		sceKernelExitProcess(0);
	void *buf = malloc(0x100);
	memset(buf, 0, 0x100);
	vshIoUmount(0x300, 0, 0, 0);
	vshIoUmount(0x300, 1, 0, 0);
	_vshIoMount(0x300, 0, 2, buf);
	sceIoMkdir("vs0:/data/external/itls/", 0777);
	printf("处理中...\n");
	switch(sel) {
		case 0:
			if (cfg[0] == 0) {
				printf("正在安装 iTLS... \n");
				installPlugin(0);
				installCompat(0);
				installIapp(0);
				installCerts(0);
			} else {
				printf("正在卸载 iTLS... \n");
				installPlugin(1);
				installCompat(1);
				installIapp(1);
				installCerts(1);
			}
			break;
		case 1:
			installPlugin(69);
			break;
		case 2:
			installCompat(69);
			break;
		case 3:
			installIapp(69);
			break;
		case 4:
			installCerts(69);
			break;
	}
	printf("完成，3 秒后重启系统\n");
	sceKernelDelayThread(3 * 1000 * 1000);
	scePowerRequestColdReset();
	sceKernelExitProcess(0);
	return 0;
}

int main()
{
	psvDebugScreenInit();
	psvDebugScreenClear(COLOR_BLACK);
	psvDebugScreenSetFgColor(COLOR_GREEN);
	SceCtrlData pad;
	
	int l = 1;// happens
	
	if (ex("ur0:tai/itls.suprx") == 1)
		sceIoRemove("ur0:tai/itls.suprx");
	if (!ex("vs0:sys/external/libhttp.supr0") && !ex("vs0:/data/external/webcore/ScePsp2Compat.supr0")) {
		cfg[1] = ex("ur0:tai/itls.skprx");
		cfg[2] = ex(new_modules[0]);
		cfg[3] = ex(new_modules[1]);
		cfg[4] = ex("vs0:/data/external/cert/CA_LIST.cer_old");
		cfg[0] = cfg[1] & cfg[2] & cfg[3] & cfg[4];
	}
	
	smenu();
		
	while (l == 1) {
			sceCtrlPeekBufferPositive(0, &pad, 1);
			if (pad.buttons == SCE_CTRL_CROSS) {
				work();
				sel = 0;
				smenu();
				sceKernelDelayThread(0.35 * 1000 * 1000);
			} else if (pad.buttons == SCE_CTRL_UP) {
				if(sel!=0){
					sel--;
				}
				smenu();
				sceKernelDelayThread(0.3 * 1000 * 1000);
			} else if (pad.buttons == SCE_CTRL_DOWN) {
				if(sel+1<optct){
					sel++;
				}
				smenu();
				sceKernelDelayThread(0.3 * 1000 * 1000);
			}
	}
	
	sceKernelDelayThread(10 * 1000 * 1000);
	sceKernelExitProcess(0);
    return 0;
}
