// D24V step 2: the platform layer for a finished download. Windows: its own call
// for saving downloads (IAttachmentExecute, as browsers use it): the file gets the
// mark of a download from the internet and the antivirus program looks at it.
// Elsewhere there is no such thing, and the answer is yes. False: Windows or the
// antivirus program does not accept the file; it may be gone afterwards.
// Not proven on real Windows yet.
#pragma once
#include <filesystem>
#include <string>
namespace ttk::update {
bool save_download(const std::filesystem::path& file,const std::string& address,std::string& why);
}
