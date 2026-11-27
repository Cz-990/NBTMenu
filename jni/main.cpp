#include <jni.h>
#include <android/log.h>
#include <GLES3/gl3.h>
#include <dlfcn.h>
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "dobby.h" // Hook 框架
#include "zygisk.hpp"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "NBTMenu", __VA_ARGS__)

// 1. 全局变量，控制菜单开关和 NBT 输入
bool menuVisible = true;
char nbtInputBuffer[512] = "{id:\"minecraft:diamond_sword\",Count:1b,tag:{ench:[{id:9s,lvl:32767s}]}}";
bool enableInject = false;

// 2. 原本的函数指针（用于拦截后恢复执行）
int (*orig_sendto)(int, const void*, size_t, int, const struct sockaddr*, socklen_t);

// 3. 伪造的 sendto 函数（在这里篡改封包）
int hooked_sendto(int sockfd, const void* buf, size_t len, int flags, const struct sockaddr* dest_addr, socklen_t addrlen) {
    if (enableInject) {
        LOGI("拦截到发包！尝试篡改 NBT...");
        // ⚠️ 真实开发中，你需要在这里解析 buf，找到 NetworkItemStackDescriptor，替换 NBT
        // 这里为了演示，仅打印日志
    }
    return orig_sendto(sockfd, buf, len, flags, dest_addr, addrlen);
}

// 4. 绘制 ImGui 悬浮窗
void DrawMenu() {
    if (!menuVisible) return;
    ImGui::Begin("NBT 编辑器 (测试版)", &menuVisible);
    ImGui::Text("输入 NBT (Mojangson):");
    ImGui::InputTextMultiline("##nbt", nbtInputBuffer, sizeof(nbtInputBuffer), ImVec2(300, 100));
    ImGui::Checkbox("开启封包拦截", &enableInject);
    if (ImGui::Button("应用并发送")) {
        LOGI("用户点击发送，数据: %s", nbtInputBuffer);
        // 触发 Hook 逻辑
    }
    ImGui::End();
}

// 5. Zygisk 模块入口
class MyModule : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api *api, JNIEnv *env) override {
        this->api = api;
        this->env = env;
    }
    void preAppSpecialize(zygisk::AppSpecializeArgs *args) override {
        // 在这里初始化 ImGui 和 Hook
        // 获取目标游戏的 .so 基址，并 DobbyHook 替换 sendto
        void* handle = dlopen("libc.so", RTLD_NOW);
        void* target = dlsym(handle, "sendto");
        DobbyHook(target, (void*)hooked_sendto, (void**)&orig_sendto);
    }
private:
    zygisk::Api *api;
    JNIEnv *env;
};

REGISTER_ZYGISK_MODULE(MyModule)
