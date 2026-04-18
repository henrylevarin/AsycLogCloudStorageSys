#include "ServerUtility.h"

int main(){
    std::cout<<ServerUtility::ServerConfigData::getInstance().content;
    std::vector<std::string> filePaths;
    ServerUtility::FileUtil::scanDirectory("/home/henrylevarin/Coding/Cpp/LogSys/CloudStorage/Server",filePaths);
    for(const auto& filePath:filePaths){
        std::cout<<filePath<<std::endl;
    }
    std::cout<<ServerUtility::FileUtil::getLastName("/home/henrylevarin/Coding/Cpp/LogSys/CloudStorage/Server/ll.cpp");
}