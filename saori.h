#ifndef SAORI_PROCESS_SAORI_H_
#define SAORI_PROCESS_SAORI_H_

#include <string>

void __initialize();
void __finalize();

bool __load(std::string path);
bool __unload();
std::string __request(std::string request);

#endif // SAORI_PROCESS_SAORI_H_
