//
// Created by qxx on 2025/11/15.
//

#include "interface_backend.h"

#ifdef BACKEND_MNN
#include <mnn_backend.h>
#endif
#ifdef BACKEND_TENSORRT
#include <trt_backend.h>
#endif
#ifdef BACKEND_ORT
#include <ort_backend.h>
#endif

namespace InterfaceBackend {
    std::unique_ptr<InterfaceBackend> create_backend() {
#ifdef BACKEND_MNN
        return std::make_unique<MNNBackend>();
#endif
#ifdef BACKEND_TENSORRT
        return std::make_unique<TRTBackend>();
#endif
#ifdef BACKEND_ORT
        return std::make_unique<ORTBackend>();
#endif
    }
}
