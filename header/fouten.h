#pragma once

#include <stdexcept>
#include <string>

namespace zeeslag::logica {

/// Een schip kan niet op de gevraagde plaats liggen (buiten het bord, overlappend of tegen een ander schip).
class OngeldigePlaatsing : public std::runtime_error {
public:
    explicit OngeldigePlaatsing(const std::string& reden) : std::runtime_error(reden) {}
};

/// Er wordt geschoten op een vak dat al beschoten is.
class OngeldigSchot : public std::runtime_error {
public:
    explicit OngeldigSchot(const std::string& reden) : std::runtime_error(reden) {}
};

}  // namespace zeeslag::logica
