#pragma once

// Stage 1 CLEAN lab — Unity/IL2CPP resolver.
//
// This is the ONE carry-over from the existing project: the resolver
// layer adapted from native/sg_sdk.hpp (il2cpp API resolution,
// class/field/method lookup by name, service-registry reading,
// safe pointer/string/array/list/dictionary readers), plus the
// generic collection readers the experiment ticks need. No
// game-feature logic lives here: nothing about solvers, licensing,
// menus, or any product behaviour.
//
// The framework logger writes lab.log in the game's external files
// dir (experiment data lives in experiments/ next to it).

#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <mutex>
#include <dlfcn.h>
#include <unistd.h>
#include <sys/stat.h>

namespace lab {

class LabFileLogger {
public:
    static LabFileLogger& Get() { static LabFileLogger inst; return inst; }

    bool Init() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (file_) return true;
        std::string pkg = ReadPackageName();
        dir_ = "/storage/emulated/0/Android/data/" + pkg + "/files";
        mkdir(dir_.c_str(), 0770);
        path_ = dir_ + "/sgsuggest.log";
        {
            std::string oldest = path_ + "." + std::to_string(kBackups);
            remove(oldest.c_str());
            for (int i = kBackups - 1; i >= 1; --i) {
                rename((path_ + "." + std::to_string(i)).c_str(),
                       (path_ + "." + std::to_string(i + 1)).c_str());
            }
            rename(path_.c_str(), (path_ + ".1").c_str());
        }
        file_ = fopen(path_.c_str(), "w");
        if (!file_) return false;
        size_ = 0;
        return true;
    }

    const std::string& Path() const { return path_; }
    const std::string& Dir() const { return dir_; }

    void Write(const char* level, const char* fmt, ...) {
        char msg[2048];
        va_list ap; va_start(ap, fmt);
        vsnprintf(msg, sizeof(msg), fmt, ap);
        va_end(ap);

        struct timespec ts{}; clock_gettime(CLOCK_REALTIME, &ts);
        struct tm tmv{}; localtime_r(&ts.tv_sec, &tmv);
        char line[2300];
        int n = snprintf(line, sizeof(line),
                         "%04d-%02d-%02d %02d:%02d:%02d.%03ld [%s] [tid %ld] %s\n",
                         tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                         tmv.tm_hour, tmv.tm_min, tmv.tm_sec, ts.tv_nsec / 1000000,
                         level, (long)gettid(), msg);
        if (n <= 0) return;

        std::lock_guard<std::mutex> lock(mutex_);
        if (!file_) return;
        if (size_ + (size_t)n > kMaxBytes) RotateLocked();
        fwrite(line, 1, (size_t)n, file_);
        fflush(file_);
        size_ += (size_t)n;
    }

private:
    static constexpr size_t kMaxBytes = 1u << 20;
    static constexpr int kBackups = 3;

    static std::string ReadPackageName() {
        FILE* f = fopen("/proc/self/cmdline", "r");
        if (!f) return "unknown";
        char buf[256] = {0};
        size_t r = fread(buf, 1, sizeof(buf) - 1, f);
        fclose(f);
        if (r == 0) return "unknown";
        std::string s(buf);
        auto colon = s.find(':');
        if (colon != std::string::npos) s = s.substr(0, colon);
        return s.empty() ? "unknown" : s;
    }

    void RotateLocked() {
        if (file_) { fclose(file_); file_ = nullptr; }
        std::string oldest = path_ + "." + std::to_string(kBackups);
        remove(oldest.c_str());
        for (int i = kBackups - 1; i >= 1; --i) {
            rename((path_ + "." + std::to_string(i)).c_str(),
                   (path_ + "." + std::to_string(i + 1)).c_str());
        }
        rename(path_.c_str(), (path_ + ".1").c_str());
        file_ = fopen(path_.c_str(), "a");
        size_ = 0;
    }

    std::mutex mutex_;
    FILE* file_ = nullptr;
    std::string dir_, path_;
    size_t size_ = 0;
};

#define LABLOGI(...) ::lab::LabFileLogger::Get().Write("INFO", __VA_ARGS__)
#define LABLOGW(...) ::lab::LabFileLogger::Get().Write("WARN", __VA_ARGS__)
#define LABLOGE(...) ::lab::LabFileLogger::Get().Write("ERROR", __VA_ARGS__)

struct SgIl2CppType {
    void* data;
    uint32_t bits;
};
static_assert(sizeof(SgIl2CppType) == 16, "Il2CppType must be 16 bytes on arm64");
struct SgGenericInst {
    int32_t type_argc;
    const SgIl2CppType** type_argv;
};
struct SgGenericContext {
    const SgGenericInst* class_inst;
    const SgGenericInst* method_inst;
};
struct SgGenericClass {
    const SgIl2CppType* type;
    SgGenericContext context;
    void* cached_class;
};
constexpr uint32_t kTypeClass = 0x12;
constexpr uint32_t kTypeGenericInst = 0x15;
inline uint32_t SgTypeEnum(const SgIl2CppType* t) {
    return t ? ((t->bits >> 16) & 0xFF) : 0;
}

struct Il2CppApi {
    using DomainGet = void* (*)();
    using DomainGetAssemblies = void** (*)(void*, size_t*);
    using AssemblyGetImage = void* (*)(void*);
    using ImageGetName = const char* (*)(void*);
    using ClassFromName = void* (*)(void*, const char*, const char*);
    using ClassGetMethod = void* (*)(void*, const char*, int);
    using ClassGetField = void* (*)(void*, const char*);
    using FieldGetOffset = size_t (*)(void*);
    using RuntimeInvoke = void* (*)(void*, void*, void**, void**);
    using ObjectUnbox = void* (*)(void*);
    using ObjectGetClass = void* (*)(void*);
    using StringChars = const uint16_t* (*)(void*);
    using StringLength = int32_t (*)(void*);
    using ArrayLength = uint32_t (*)(void*);
    using ThreadAttach = void* (*)(void*);
    using ThreadCurrent = void* (*)();
    using ClassGetType = const SgIl2CppType* (*)(void*);
    using ClassFromType = void* (*)(const SgIl2CppType*);
    using ClassGetName = const char* (*)(void*);
    using ClassGetNestedTypes = void* (*)(void*, void**);
    using FieldStaticGetValue = void (*)(void*, void*);
    using RuntimeClassInit = void (*)(void*);
    using TypeGetClassOrElementClass = void* (*)(const SgIl2CppType*);
    using TypeGetObject = void* (*)(const SgIl2CppType*);
    using ClassGetNamespace = const char* (*)(void*);
    using ClassGetParent = void* (*)(void*);
    using ClassArrayElementSize = size_t (*)(void*);
    using FieldGetType = const SgIl2CppType* (*)(void*);
    using ClassGetElementClass = void* (*)(void*);
    using ClassIsAssignableFrom = bool (*)(void*, void*);
    using ArrayNew = void* (*)(void*, size_t);
    using ObjectNew = void* (*)(void*);
    using GcHandleNew = uint32_t (*)(void*, bool);
    using GcHandleGetTarget = void* (*)(uint32_t);
    using GcHandleFree = void (*)(uint32_t);

    DomainGet domain_get = nullptr;
    DomainGetAssemblies domain_get_assemblies = nullptr;
    AssemblyGetImage assembly_get_image = nullptr;
    ImageGetName image_get_name = nullptr;
    ClassFromName class_from_name = nullptr;
    ClassGetMethod class_get_method_from_name = nullptr;
    ClassGetField class_get_field_from_name = nullptr;
    FieldGetOffset field_get_offset = nullptr;
    RuntimeInvoke runtime_invoke = nullptr;
    ObjectUnbox object_unbox = nullptr;
    ObjectGetClass object_get_class = nullptr;
    StringChars string_chars = nullptr;
    StringLength string_length = nullptr;
    ArrayLength array_length = nullptr;
    ThreadAttach thread_attach = nullptr;
    ThreadCurrent thread_current = nullptr;
    ClassGetType class_get_type = nullptr;
    ClassFromType class_from_type = nullptr;
    ClassGetName class_get_name = nullptr;
    ClassGetNestedTypes class_get_nested_types = nullptr;
    FieldStaticGetValue field_static_get_value = nullptr;
    RuntimeClassInit runtime_class_init = nullptr;
    TypeGetClassOrElementClass type_get_class_or_element_class = nullptr;
    TypeGetObject type_get_object = nullptr;
    ClassGetNamespace class_get_namespace = nullptr;
    ClassGetParent class_get_parent = nullptr;
    ClassArrayElementSize class_array_element_size = nullptr;
    FieldGetType field_get_type = nullptr;
    ClassGetElementClass class_get_element_class = nullptr;
    ClassIsAssignableFrom class_is_assignable_from = nullptr;
    ArrayNew array_new = nullptr;
    ObjectNew object_new = nullptr;
    GcHandleNew gchandle_new = nullptr;
    GcHandleGetTarget gchandle_get_target = nullptr;
    GcHandleFree gchandle_free = nullptr;

    bool Load() {
        void* h = dlopen("libil2cpp.so", RTLD_NOLOAD | RTLD_NOW);
        if (!h) h = dlopen("libil2cpp.so", RTLD_NOW);
        if (!h) { LABLOGE("resolver: libil2cpp.so not loaded"); return false; }
        auto sym = [&](const char* n) { return dlsym(h, n); };
        domain_get = (DomainGet)sym("il2cpp_domain_get");
        domain_get_assemblies = (DomainGetAssemblies)sym("il2cpp_domain_get_assemblies");
        assembly_get_image = (AssemblyGetImage)sym("il2cpp_assembly_get_image");
        image_get_name = (ImageGetName)sym("il2cpp_image_get_name");
        class_from_name = (ClassFromName)sym("il2cpp_class_from_name");
        class_get_method_from_name = (ClassGetMethod)sym("il2cpp_class_get_method_from_name");
        class_get_field_from_name = (ClassGetField)sym("il2cpp_class_get_field_from_name");
        field_get_offset = (FieldGetOffset)sym("il2cpp_field_get_offset");
        runtime_invoke = (RuntimeInvoke)sym("il2cpp_runtime_invoke");
        object_unbox = (ObjectUnbox)sym("il2cpp_object_unbox");
        object_get_class = (ObjectGetClass)sym("il2cpp_object_get_class");
        string_chars = (StringChars)sym("il2cpp_string_chars");
        string_length = (StringLength)sym("il2cpp_string_length");
        array_length = (ArrayLength)sym("il2cpp_array_length");
        thread_attach = (ThreadAttach)sym("il2cpp_thread_attach");
        thread_current = (ThreadCurrent)sym("il2cpp_thread_current");
        class_get_type = (ClassGetType)sym("il2cpp_class_get_type");
        class_from_type = (ClassFromType)sym("il2cpp_class_from_type");
        class_get_name = (ClassGetName)sym("il2cpp_class_get_name");
        class_get_nested_types = (ClassGetNestedTypes)sym("il2cpp_class_get_nested_types");
        field_static_get_value = (FieldStaticGetValue)sym("il2cpp_field_static_get_value");
        runtime_class_init = (RuntimeClassInit)sym("il2cpp_runtime_class_init");
        type_get_class_or_element_class = (TypeGetClassOrElementClass)sym("il2cpp_type_get_class_or_element_class");
        type_get_object = (TypeGetObject)sym("il2cpp_type_get_object");
        class_get_namespace = (ClassGetNamespace)sym("il2cpp_class_get_namespace");
        class_get_parent = (ClassGetParent)sym("il2cpp_class_get_parent");
        class_array_element_size = (ClassArrayElementSize)sym("il2cpp_class_array_element_size");
        field_get_type = (FieldGetType)sym("il2cpp_field_get_type");
        class_get_element_class = (ClassGetElementClass)sym("il2cpp_class_get_element_class");
        class_is_assignable_from = (ClassIsAssignableFrom)sym("il2cpp_class_is_assignable_from");
        array_new = (ArrayNew)sym("il2cpp_array_new");
        object_new = (ObjectNew)sym("il2cpp_object_new");
        gchandle_new = (GcHandleNew)sym("il2cpp_gchandle_new");
        gchandle_get_target = (GcHandleGetTarget)sym("il2cpp_gchandle_get_target");
        gchandle_free = (GcHandleFree)sym("il2cpp_gchandle_free");
        bool ok = domain_get && domain_get_assemblies && assembly_get_image &&
                  class_from_name && class_get_method_from_name && runtime_invoke &&
                  object_unbox && thread_attach;
        LABLOGI("resolver: il2cpp API %s (fields=%s strings=%s arrays=%s statics=%s generics=%s)",
               ok ? "ready" : "INCOMPLETE",
               (class_get_field_from_name && field_get_offset) ? "yes" : "NO",
               string_chars ? "yes" : "NO", array_length ? "yes" : "NO",
               field_static_get_value ? "yes" : "NO",
               (class_get_type && class_from_type) ? "yes" : "NO");
        return ok;
    }

    void* Domain() { return domain_get ? domain_get() : nullptr; }

    void EnsureThreadAttached() {
        if (thread_current && thread_current()) return;
        void* d = Domain();
        if (d && thread_attach) thread_attach(d);
    }

    void* FindImageExact(const char* wanted) {
        void* domain = Domain();
        if (!domain) return nullptr;
        size_t count = 0;
        void** assemblies = domain_get_assemblies(domain, &count);
        for (size_t i = 0; i < count; ++i) {
            void* image = assembly_get_image(assemblies[i]);
            if (!image) continue;
            const char* name = image_get_name ? image_get_name(image) : nullptr;
            if (name && std::string(name) == wanted) return image;
        }
        return nullptr;
    }

    void* FindClass(void* image, const char* ns, const char* name) {
        if (!image) return nullptr;
        return class_from_name(image, ns, name);
    }

    void* Method(void* klass, const char* name, int argc) {
        if (!klass) return nullptr;
        void* m = class_get_method_from_name(klass, name, argc);
        if (!m) LABLOGW("resolver: method %s/%d not found", name, argc);
        return m;
    }

    int FieldOffset(void* klass, const char* name) {
        if (!klass || !class_get_field_from_name || !field_get_offset) return -1;
        void* f = class_get_field_from_name(klass, name);
        if (!f) { LABLOGW("resolver: field %s not found", name); return -1; }
        return (int)field_get_offset(f);
    }

    void* FieldInfo(void* klass, const char* name) {
        if (!klass || !class_get_field_from_name) return nullptr;
        return class_get_field_from_name(klass, name);
    }
    int FieldOffsetQuiet(void* klass, const char* name) {
        void* f = FieldInfo(klass, name);
        if (!f || !field_get_offset) return -1;
        return (int)field_get_offset(f);
    }
    void* ElementClassOfArrayClass(void* arrayKlass) {
        if (!arrayKlass || !class_get_element_class) return nullptr;
        return class_get_element_class(arrayKlass);
    }
    void* ElementClassOfArrayObject(void* arrObj) {
        if (!arrObj || !object_get_class) return nullptr;
        return ElementClassOfArrayClass(object_get_class(arrObj));
    }
    void* ElementClassOfField(void* klass, const char* fieldName) {
        void* f = FieldInfo(klass, fieldName);
        if (!f || !field_get_type || !type_get_class_or_element_class)
            return nullptr;
        const SgIl2CppType* t = field_get_type(f);
        if (!t) return nullptr;
        void* c = type_get_class_or_element_class(t);
        if (!c) return nullptr;
        if (void* e = ElementClassOfArrayClass(c)) return e;
        return c;
    }
    void* GenericDefinitionClass(void* klass) {
        if (!klass || !class_get_type || !class_from_type) return nullptr;
        const SgIl2CppType* t = class_get_type(klass);
        if (!t || SgTypeEnum(t) != kTypeGenericInst || !t->data)
            return klass;
        auto* gc = (SgGenericClass*)t->data;
        if (!gc->type) return nullptr;
        return class_from_type(gc->type);
    }

    void* Invoke(void* method, void* obj, void** params) {
        if (!method) return nullptr;
        void* exc = nullptr;
        void* ret = runtime_invoke(method, obj, params, &exc);
        if (exc) { LABLOGE("resolver: invoke raised an exception"); return nullptr; }
        return ret;
    }
    bool InvokeBool(void* method, void* obj, void** params) {
        void* ret = Invoke(method, obj, params);
        if (!ret) return false;
        void* raw = object_unbox(ret);
        return raw ? *(bool*)raw : false;
    }
    int InvokeInt(void* method, void* obj, void** params) {
        void* ret = Invoke(method, obj, params);
        if (!ret) return 0;
        void* raw = object_unbox(ret);
        return raw ? *(int*)raw : 0;
    }

    // Lab extension (4.7.25): allocate a managed object without
    // running a constructor. Used exactly once — building the
    // List<int> argument for the submittest Submit invocation;
    // the caller fills the fields itself.
    void* AllocObject(void* klass) {
        if (!klass || !object_new) return nullptr;
        return object_new(klass);
    }

    std::string ReadString(void* strObj) {
        if (!strObj || !string_chars || !string_length) return "";
        int32_t len = string_length(strObj);
        if (len < 0 || len > 4096) return "";
        const uint16_t* chars = string_chars(strObj);
        if (!chars) return "";
        std::string out;
        out.reserve((size_t)len);
        for (int32_t i = 0; i < len; ++i) {
            uint32_t cp = chars[i];
            if (cp < 0x80) {
                out.push_back((char)cp);
            } else if (cp < 0x800) {
                out.push_back((char)(0xC0 | (cp >> 6)));
                out.push_back((char)(0x80 | (cp & 0x3F)));
            } else if (cp >= 0xD800 && cp <= 0xDFFF) {
                out.push_back('?');
            } else {
                out.push_back((char)(0xE0 | (cp >> 12)));
                out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
                out.push_back((char)(0x80 | (cp & 0x3F)));
            }
        }
        return out;
    }

    void* FindClassInAnyImage(const char* ns, const char* name,
                              std::string* outImageName = nullptr) {
        void* domain = Domain();
        if (!domain) return nullptr;
        size_t count = 0;
        void** assemblies = domain_get_assemblies(domain, &count);
        for (size_t i = 0; i < count; ++i) {
            void* image = assembly_get_image(assemblies[i]);
            if (!image) continue;
            void* k = class_from_name(image, ns, name);
            if (k) {
                if (outImageName && image_get_name)
                    *outImageName = image_get_name(image) ?: "";
                return k;
            }
        }
        return nullptr;
    }

    void* FindNestedClass(void* declaring, const char* name) {
        if (!declaring || !class_get_nested_types || !class_get_name)
            return nullptr;
        void* iter = nullptr;
        while (void* nested = class_get_nested_types(declaring, &iter)) {
            const char* n = class_get_name(nested);
            if (n && std::string(n) == name) return nested;
        }
        return nullptr;
    }

    void* InflateGenericClass(void* defClass, void* argClass, const char* tag) {
        if (!defClass || !argClass || !class_get_type || !class_from_type)
            return nullptr;
        struct Slot {
            SgGenericClass gclass;
            SgGenericInst inst;
            const SgIl2CppType* argv[1];
            SgIl2CppType instType;
            void* defClass;
            void* argClass;
            void* result;
        };
        static Slot slots[64];
        static int slotCount = 0;
        for (int i = 0; i < slotCount; ++i)
            if (slots[i].defClass == defClass && slots[i].argClass == argClass)
                return slots[i].result;
        if (slotCount >= 64) { LABLOGE("generics: slot pool full (%s)", tag); return nullptr; }
        Slot& s = slots[slotCount++];
        s.defClass = defClass; s.argClass = argClass; s.result = nullptr;
        s.argv[0] = class_get_type(argClass);
        s.inst.type_argc = 1;
        s.inst.type_argv = s.argv;
        s.gclass.type = class_get_type(defClass);
        s.gclass.context.class_inst = &s.inst;
        s.gclass.context.method_inst = nullptr;
        s.gclass.cached_class = nullptr;
        s.instType.data = &s.gclass;
        s.instType.bits = (kTypeGenericInst << 16);
        void* closed = class_from_type(&s.instType);
        if (!closed) { LABLOGE("generics: %s: class_from_type returned null", tag); return nullptr; }
        const char* wantName = class_get_name ? class_get_name(defClass) : nullptr;
        const char* gotName = class_get_name ? class_get_name(closed) : nullptr;
        const SgIl2CppType* ct = class_get_type(closed);
        bool shapeOk = false;
        if (ct && SgTypeEnum(ct) == kTypeGenericInst && ct->data) {
            auto* gc = (SgGenericClass*)ct->data;
            if (gc->context.class_inst && gc->context.class_inst->type_argc == 1 &&
                gc->context.class_inst->type_argv &&
                gc->context.class_inst->type_argv[0] &&
                type_get_class_or_element_class &&
                type_get_class_or_element_class(gc->context.class_inst->type_argv[0]) == argClass)
                shapeOk = true;
        }
        bool nameOk = wantName && gotName && std::string(wantName) == gotName;
        LABLOGI("generics: %s -> closed=%p name=%s(%s) genericinst-shape=%s",
               tag, closed, gotName ?: "?", nameOk ? "match" : "MISMATCH",
               shapeOk ? "ok" : "BAD");
        if (!nameOk || !shapeOk) return nullptr;
        s.result = closed;
        return closed;
    }

    bool StaticFieldValue(void* klass, const char* fieldName, void** out) {
        if (!klass || !out || !class_get_field_from_name || !field_static_get_value)
            return false;
        *out = nullptr;
        void* field = class_get_field_from_name(klass, fieldName);
        if (!field) {
            LABLOGW("statics: field %s not found on class %p", fieldName, klass);
            return false;
        }
        if (runtime_class_init) runtime_class_init(klass);
        field_static_get_value(field, out);
        return true;
    }

    std::string ClassFullName(void* klass) {
        if (!klass || !class_get_name) return "";
        const char* n = class_get_name(klass);
        if (!n) return "";
        const char* ns = class_get_namespace ? class_get_namespace(klass) : nullptr;
        if (ns && *ns) return std::string(ns) + "." + n;
        return n;
    }
    std::string ObjClassFullName(void* obj) {
        if (!obj || !object_get_class) return "";
        return ClassFullName(object_get_class(obj));
    }
    bool ClassIsOrDerives(void* klass, void* base) {
        if (!klass || !base) return false;
        for (int i = 0; klass && i < 40; ++i) {
            if (klass == base) return true;
            if (!class_get_parent) return false;
            klass = class_get_parent(klass);
        }
        return false;
    }
    void* TypeObjectClass(void* typeObj) {
        if (!typeObj || !type_get_class_or_element_class) return nullptr;
        if ((uintptr_t)typeObj < 0x10000 || ((uintptr_t)typeObj & 0x7)) return nullptr;
        auto* t = *(const SgIl2CppType**)((char*)typeObj + 0x10);
        if (!t || !t->data) return nullptr;
        uint32_t e = SgTypeEnum(t);
        if (e != 0x11 && e != kTypeClass && e != kTypeGenericInst)
            return nullptr;
        return type_get_class_or_element_class(t);
    }
    std::string TypeObjectName(void* typeObj) {
        void* k = TypeObjectClass(typeObj);
        return k ? ClassFullName(k) : std::string("");
    }
    // The System.Type object (RuntimeType instance) for a class —
    // the argument shape static Type-taking methods expect
    // (e.g. UnityEngine.Object.FindObjectsOfType(Type)).
    void* ClassTypeObject(void* klass) {
        if (!klass || !class_get_type || !type_get_object)
            return nullptr;
        const SgIl2CppType* t = class_get_type(klass);
        return t ? type_get_object(t) : nullptr;
    }
    void* GenericArgClass(void* closedKlass) {
        if (!closedKlass || !class_get_type || !type_get_class_or_element_class)
            return nullptr;
        const SgIl2CppType* t = class_get_type(closedKlass);
        if (!t || SgTypeEnum(t) != kTypeGenericInst || !t->data) return nullptr;
        auto* gc = (SgGenericClass*)t->data;
        if (!gc->context.class_inst || gc->context.class_inst->type_argc < 1 ||
            !gc->context.class_inst->type_argv ||
            !gc->context.class_inst->type_argv[0])
            return nullptr;
        return type_get_class_or_element_class(gc->context.class_inst->type_argv[0]);
    }
};

inline Il2CppApi& Api() { static Il2CppApi api; return api; }

inline void* ReadPtr(void* obj, int offset) {
    if (!obj || offset < 0) return nullptr;
    return *(void**)((char*)obj + offset);
}
inline int ReadInt(void* obj, int offset) {
    if (!obj || offset < 0) return 0;
    return *(int*)((char*)obj + offset);
}
inline short ReadShort(void* obj, int offset) {
    if (!obj || offset < 0) return 0;
    return *(short*)((char*)obj + offset);
}
inline bool ReadBool(void* obj, int offset) {
    if (!obj || offset < 0) return false;
    return *(bool*)((char*)obj + offset);
}
inline bool IsObjOf(void* obj, void* klass) {
    if (!obj || !klass) return false;
    return *(void**)obj == klass;
}
inline bool PtrOk(const void* p) {
    return p && (uintptr_t)p >= 0x10000 && (((uintptr_t)p) & 0x7) == 0;
}
inline uint32_t ArrayLen(void* arr) {
    if (!arr) return 0;
    if (Api().array_length) return Api().array_length(arr);
    return (uint32_t)(uintptr_t)*(size_t*)((char*)arr + 0x18);
}
inline void* ArrayElemPtr(void* arr, uint32_t i) {
    if (!arr) return nullptr;
    return *(void**)((char*)arr + 0x20 + (size_t)i * sizeof(void*));
}
inline uint8_t ArrayElemByte(void* arr, uint32_t i) {
    if (!arr) return 0;
    return *(uint8_t*)((char*)arr + 0x20 + i);
}

// ---- Generic collection readers (List / HashSet / Dictionary) ----
// Layouts are resolved by field NAME at first use from a live object,
// never assumed: the same proven approach as the product's readers.

inline int& ListItemsOff() { static int v = 0x10; return v; }
inline int& ListSizeOff() { static int v = 0x18; return v; }
inline bool& ListOffsetsKnown() { static bool v = false; return v; }

inline void ResolveListOffsets(void* anyList) {
    if (ListOffsetsKnown() || !anyList || !Api().object_get_class) return;
    void* lc = Api().object_get_class(anyList);
    if (!lc) return;
    int io = Api().FieldOffset(lc, "_items");
    int so = Api().FieldOffset(lc, "_size");
    if (io > 0 && so > 0) {
        ListItemsOff() = io; ListSizeOff() = so; ListOffsetsKnown() = true;
        LABLOGI("reader: List<T> layout _items=0x%x _size=0x%x", io, so);
    }
}

inline void* ListItems(void* list, int* outSize) {
    if (outSize) *outSize = 0;
    if (!PtrOk(list)) return nullptr;
    ResolveListOffsets(list);
    void* items = ReadPtr(list, ListItemsOff());
    int size = ReadInt(list, ListSizeOff());
    if (!PtrOk(items) || size < 0 || size > 8192 ||
        (uint32_t)size > ArrayLen(items))
        return nullptr;
    if (outSize) *outSize = size;
    return items;
}

inline bool IsArrayObj(void* obj) {
    if (!obj || !Api().object_get_class || !Api().class_get_name) return false;
    const char* n = Api().class_get_name(Api().object_get_class(obj));
    return n && std::strstr(n, "[]") != nullptr;
}

struct CollLayout {
    void* forClass = nullptr;
    void* failedForClass = nullptr;
    void* elemClass = nullptr;
    int entriesOff = -1, countOff = -1;
    int hashOff = -1, keyOff = -1, valueOff = -1;
    size_t elemSize = 0;
    bool ok = false;
};

inline bool ResolveCollLayout(void* collObj, bool isDict, CollLayout& out) {
    auto& api = Api();
    if (!collObj || !api.object_get_class) return false;
    void* kc = api.object_get_class(collObj);
    if (!kc) return false;
    if (out.ok && out.forClass == kc) return true;
    if (out.failedForClass == kc) return false;
    const char* kind = isDict ? "Dictionary" : "HashSet";
    const char* entriesName = isDict ? "_entries" : "_slots";
    const char* elemName = isDict ? "Entry" : "Slot";
    CollLayout L;
    L.entriesOff = api.FieldOffsetQuiet(kc, entriesName);
    if (L.entriesOff < 0)
        L.entriesOff = api.FieldOffsetQuiet(kc, isDict ? "_slots" : "_entries");
    L.countOff = api.FieldOffsetQuiet(kc, "_count");
    void* entriesArr = (L.entriesOff >= 0) ? ReadPtr(collObj, L.entriesOff)
                                           : nullptr;
    void* cands[4] = {nullptr, nullptr, nullptr, nullptr};
    const char* candHow[4] = {"", "", "", ""};
    if (entriesArr) {
        cands[0] = api.ElementClassOfArrayObject(entriesArr);
        candHow[0] = "array-element-class";
    }
    cands[1] = api.ElementClassOfField(kc, entriesName);
    candHow[1] = "field-type";
    if (void* def = api.GenericDefinitionClass(kc)) {
        cands[2] = api.FindNestedClass(def, elemName);
        candHow[2] = "nested-on-definition";
    }
    cands[3] = api.FindNestedClass(kc, elemName);
    candHow[3] = "nested-on-live-class";
    void* elemKlass = nullptr;
    const char* how = "";
    int hashOff = -1, keyOff = -1, valueOff = -1;
    for (int i = 0; i < 4; ++i) {
        void* ek = cands[i];
        if (!ek) continue;
        int h = api.FieldOffsetQuiet(ek, "hashCode");
        int k = isDict ? api.FieldOffsetQuiet(ek, "key") : -1;
        int v = api.FieldOffsetQuiet(ek, "value");
        if (h >= 0 && v >= 0 && (!isDict || k >= 0)) {
            elemKlass = ek; how = candHow[i];
            hashOff = h; keyOff = k; valueOff = v;
            break;
        }
    }
    if (elemKlass) {
        L.elemClass = elemKlass;
        L.hashOff = hashOff >= 0x10 ? hashOff - 0x10 : -1;
        L.keyOff = keyOff >= 0x10 ? keyOff - 0x10 : (isDict ? -1 : keyOff);
        L.valueOff = valueOff >= 0x10 ? valueOff - 0x10 : -1;
        if (api.class_array_element_size)
            L.elemSize = api.class_array_element_size(elemKlass);
        size_t maxEnd = 0;
        if (L.hashOff >= 0) maxEnd = maxEnd > (size_t)L.hashOff + 4 ? maxEnd : (size_t)L.hashOff + 4;
        if (L.keyOff >= 0) maxEnd = maxEnd > (size_t)L.keyOff + 8 ? maxEnd : (size_t)L.keyOff + 8;
        if (L.valueOff >= 0) maxEnd = maxEnd > (size_t)L.valueOff + 8 ? maxEnd : (size_t)L.valueOff + 8;
        if (L.elemSize == 0 || L.elemSize > 4096 || L.elemSize < maxEnd)
            L.elemSize = 0;
    }
    L.ok = L.entriesOff >= 0 && L.countOff >= 0 && L.hashOff >= 0 &&
           L.valueOff >= 0 && (!isDict || L.keyOff >= 0) &&
           L.elemSize > 0 && L.elemSize <= 4096;
    if (L.ok) {
        L.forClass = kc;
        out = L;
        LABLOGI("lab: %s layout resolved via %s (entries@0x%x count@0x%x "
               "elem=%s hash@0x%x key@0x%x value@0x%x stride=%zu)",
               kind, how, L.entriesOff, L.countOff,
               api.ClassFullName(elemKlass).c_str(), L.hashOff, L.keyOff,
               L.valueOff, L.elemSize);
    } else {
        out.failedForClass = kc;
        LABLOGW("lab: %s layout NOT resolved (entries=%d count=%d "
               "elemClass=%p hash=%d key=%d value=%d stride=%zu)",
               kind, L.entriesOff, L.countOff, elemKlass, L.hashOff,
               L.keyOff, L.valueOff, L.elemSize);
    }
    return L.ok;
}

// cb(index, keyOrNull, value) — return false to stop early.
template <typename F>
inline void ForEachEntryImpl(void* collObj, bool isDict, CollLayout& layout,
                             int maxCount, uint32_t maxArrLen, F&& cb) {
    if (!collObj || (uintptr_t)collObj < 0x10000) return;
    if (!ResolveCollLayout(collObj, isDict, layout)) return;
    void* entries = ReadPtr(collObj, layout.entriesOff);
    int count = ReadInt(collObj, layout.countOff);
    if (!entries || (uintptr_t)entries < 0x10000 ||
        ((uintptr_t)entries & 0x7) || count < 0 || count > maxCount)
        return;
    uint32_t arrLen = ArrayLen(entries);
    if (arrLen > maxArrLen) return;
    const char* dataBegin = (char*)entries + 0x20;
    const char* dataEnd = dataBegin + (size_t)arrLen * layout.elemSize;
    for (uint32_t i = 0; i < arrLen; ++i) {
        char* e = (char*)dataBegin + (size_t)i * layout.elemSize;
        if (e < dataBegin || e + layout.elemSize > dataEnd) break;
        int hash = *(int*)(e + layout.hashOff);
        if (hash < 0) continue;
        void* key = isDict ? *(void**)(e + layout.keyOff) : nullptr;
        void* val = *(void**)(e + layout.valueOff);
        if (!cb((int)i, key, val)) break;
    }
}

template <typename F>
inline void ForEachEntry(void* collObj, bool isDict, CollLayout& layout, F&& cb) {
    ForEachEntryImpl(collObj, isDict, layout, 512, 4096,
                     [&](int i, void* k, void* v) {
                         cb(i, k, v);
                         return true;
                     });
}

inline CollLayout& SetLayout() { static CollLayout l; return l; }
inline CollLayout& DictLayout() { static CollLayout l; return l; }

// Dictionary<int,int> reader (entry layout resolved from the live
// dictionary's own class, as in the product reader).
inline bool ReadIntDict(void* dict, std::vector<std::pair<int, int>>& out) {
    out.clear();
    auto& api = Api();
    if (!PtrOk(dict) || !api.object_get_class) return false;
    void* dc = api.object_get_class(dict);
    int entriesOff = api.FieldOffsetQuiet(dc, "_entries");
    int countOff = api.FieldOffsetQuiet(dc, "_count");
    if (entriesOff < 0 || countOff < 0) return false;
    void* entries = ReadPtr(dict, entriesOff);
    int count = ReadInt(dict, countOff);
    if (!PtrOk(entries) || count < 0 || count > 512) return false;
    uint32_t arrLen = ArrayLen(entries);
    if (arrLen == 0 || arrLen > 4096) return false;
    void* elemClass = api.ElementClassOfArrayObject(entries);
    if (!elemClass) return false;
    int hashOff = api.FieldOffsetQuiet(elemClass, "hashCode");
    int keyOff = api.FieldOffsetQuiet(elemClass, "key");
    int valOff = api.FieldOffsetQuiet(elemClass, "value");
    if (hashOff < 0x10 || keyOff < 0x10 || valOff < 0x10) return false;
    hashOff -= 0x10; keyOff -= 0x10; valOff -= 0x10;
    size_t stride = api.class_array_element_size
                        ? api.class_array_element_size(elemClass)
                        : 0;
    if (stride == 0 || stride > 64) return false;
    const char* base = (const char*)entries + 0x20;
    int seen = 0;
    for (uint32_t i = 0; i < arrLen && seen < count; ++i) {
        const char* e = base + (size_t)i * stride;
        if (*(const int*)(e + hashOff) < 0) continue;
        ++seen;
        out.push_back({*(const int*)(e + keyOff), *(const int*)(e + valOff)});
    }
    return true;
}

// Dictionary<string,int> reader (same entry walk, string keys).
inline bool ReadStringIntDict(
    void* dict, std::vector<std::pair<std::string, int>>& out) {
    out.clear();
    auto& api = Api();
    if (!PtrOk(dict) || !api.object_get_class) return false;
    void* dc = api.object_get_class(dict);
    int entriesOff = api.FieldOffsetQuiet(dc, "_entries");
    int countOff = api.FieldOffsetQuiet(dc, "_count");
    if (entriesOff < 0 || countOff < 0) return false;
    void* entries = ReadPtr(dict, entriesOff);
    int count = ReadInt(dict, countOff);
    if (!PtrOk(entries) || count < 0 || count > 512) return false;
    uint32_t arrLen = ArrayLen(entries);
    if (arrLen == 0 || arrLen > 4096) return false;
    void* elemClass = api.ElementClassOfArrayObject(entries);
    if (!elemClass) return false;
    int hashOff = api.FieldOffsetQuiet(elemClass, "hashCode");
    int keyOff = api.FieldOffsetQuiet(elemClass, "key");
    int valOff = api.FieldOffsetQuiet(elemClass, "value");
    if (hashOff < 0x10 || keyOff < 0x10 || valOff < 0x10) return false;
    hashOff -= 0x10; keyOff -= 0x10; valOff -= 0x10;
    size_t stride = api.class_array_element_size
                        ? api.class_array_element_size(elemClass)
                        : 0;
    if (stride == 0 || stride > 64) return false;
    const char* base = (const char*)entries + 0x20;
    int seen = 0;
    for (uint32_t i = 0; i < arrLen && seen < count; ++i) {
        const char* e = base + (size_t)i * stride;
        if (*(const int*)(e + hashOff) < 0) continue;
        ++seen;
        void* k = *(void* const*)(e + keyOff);
        int v = *(const int*)(e + valOff);
        out.push_back({k ? api.ReadString(k) : std::string(""), v});
    }
    return true;
}

// Reads a string collection held as an array, a List<string>, or a
// HashSet<string> (the shapes the game uses for word lists).
inline bool ReadStringsColl(void* coll, std::vector<std::string>& out,
                            int maxItems, int* outTotal,
                            CollLayout& setLayout) {
    out.clear();
    if (outTotal) *outTotal = 0;
    if (!PtrOk(coll)) return false;
    if (IsArrayObj(coll)) {
        uint32_t n = ArrayLen(coll);
        if (n > 4096) return false;
        if (outTotal) *outTotal = (int)n;
        for (uint32_t i = 0; i < n && (int)i < maxItems; ++i) {
            void* s = ArrayElemPtr(coll, i);
            out.push_back(s ? Api().ReadString(s) : std::string(""));
        }
        return true;
    }
    std::string cn = Api().ObjClassFullName(coll);
    if (cn.find("List") != std::string::npos) {
        int size = 0;
        void* items = ListItems(coll, &size);
        if (!items) return false;
        if (outTotal) *outTotal = size;
        for (int i = 0; i < size && i < maxItems; ++i) {
            void* s = ArrayElemPtr(items, (uint32_t)i);
            out.push_back(s ? Api().ReadString(s) : std::string(""));
        }
        return true;
    }
    if (cn.find("HashSet") != std::string::npos) {
        bool any = false;
        ForEachEntry(coll, false, setLayout,
                     [&](int, void*, void* val) {
                         any = true;
                         if (outTotal) ++*outTotal;
                         if ((int)out.size() < maxItems && val)
                             out.push_back(Api().ReadString(val));
                     });
        return any;
    }
    return false;
}

// Reads an int collection held as an int[] array or a List<int>.
inline bool ReadIntListColl(void* coll, std::vector<int>& out, int maxItems) {
    out.clear();
    if (!PtrOk(coll)) return false;
    if (IsArrayObj(coll)) {
        uint32_t n = ArrayLen(coll);
        if (n > 512) return false;
        const char* base = (const char*)coll + 0x20;
        for (uint32_t i = 0; i < n && (int)i < maxItems; ++i)
            out.push_back(*(const int*)(base + (size_t)i * 4));
        return true;
    }
    int size = 0;
    void* items = ListItems(coll, &size);
    if (!items) return false;
    if ((uint32_t)size > ArrayLen(items)) return false;
    const char* base = (const char*)items + 0x20;
    for (int i = 0; i < size && i < maxItems; ++i)
        out.push_back(*(const int*)(base + (size_t)i * 4));
    return true;
}

}  // namespace lab
