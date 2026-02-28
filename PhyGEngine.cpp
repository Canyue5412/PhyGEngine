// PhyGEngine.cpp: 定义应用程序的入口点。
//

#include "PhyGEngine.h"

using namespace std;

int main() {
    // 测试 Eigen
    Eigen::Vector3d v(1, 2, 3);
    std::cout << "Eigen test: " << v.transpose() << std::endl;

    // 测试 Vulkan
    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "PhyGEngine";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_0;

    std::cout << "Vulkan test: App info created successfully" << std::endl;
    std::cout << "Vulkan API Version: " << VK_API_VERSION_MAJOR(appInfo.apiVersion)
        << "." << VK_API_VERSION_MINOR(appInfo.apiVersion) << std::endl;

    return 0;
}