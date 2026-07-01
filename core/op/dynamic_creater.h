/*
Copyright 2026 The DagFrame Authors

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#pragma once

#include <cxxabi.h>
#include <functional>
#include <memory>
#include <string>
#include <typeinfo>
#include <unordered_map>
#include <vector>

#include <glog/logging.h>

namespace dag_frame {

// Object factory for dynamic object creation by type name.
// This factory allows registering creation functions and creating objects by name.
template <typename T, typename... Targs>
class ObjectFactory {
 public:
  // Returns the singleton instance of the factory.
  //
  // Returns:
  //   Pointer to the factory instance.
  static ObjectFactory* Instance() {
    static ObjectFactory<T, Targs...> dynamic_factory;
    return &dynamic_factory;
  }

  virtual ~ObjectFactory() {}

  // Registers a creation function with the given type name.
  // The creation function is a factory method that creates instances of type T.
  //
  // Args:
  //   type_name: The name to register for this type.
  //   p_func: The creation function.
  //
  // Returns:
  //   True if registration succeeded, false otherwise.
  bool Regist(const std::string& type_name, std::function<T*(Targs&&... args)> p_func) {
    if (nullptr == p_func)
      return false;
    bool b_reg = create_function_map_.insert(std::make_pair(type_name, p_func)).second;
    return b_reg;
  }

  // Creates an object by type name.
  //
  // Args:
  //   type_name: The name of the type to create.
  //   args: Arguments to forward to the creation function.
  //
  // Returns:
  //   Pointer to the created object, or nullptr if type not found.
  T* Create(const std::string& type_name, Targs&&... args) {
    auto iter = create_function_map_.find(type_name);
    if (iter == create_function_map_.end()) {
      return nullptr;
    } else {
      return iter->second(std::forward<Targs>(args)...);
    }
  }

  // Returns all registered type names.
  //
  // Args:
  //   names: Output vector to store the type names.
  void AllNames(std::vector<std::string>* names) const {
    for (auto&& i : create_function_map_) {
      names->push_back(i.first);
    }
  }

 private:
  ObjectFactory() = default;
  // Map from type name to creation function.
  std::unordered_map<std::string, std::function<T*(Targs&&...)> > create_function_map_;
};

// Mixin class for enabling dynamic object creation.
// Classes that inherit from this mixin will be automatically registered
// with the ObjectFactory and can be created by name.
template <typename BaseT, typename T, typename... Targs>
class DynamicCreater {
 public:
  // Registration helper that registers the class with the ObjectFactory.
  struct Register {
    Register() {
      char* demangle_name =
          abi::__cxa_demangle(typeid(T).name(), nullptr, nullptr, nullptr);  // NOLINT
      std::string type_name;
      if (nullptr != demangle_name) {
        type_name = demangle_name;
        free(demangle_name);
      }
      ObjectFactory<BaseT, Targs...>::Instance()->Regist(type_name, CreateObject);
    }

    ~Register() {}

    // No-op function to ensure the register_ member is instantiated.
    inline void do_nothing() const {}
  };

  DynamicCreater() {
    // Ensures the register_ instance is created before any dynamic creation.
    register_.do_nothing();
  }

  virtual ~DynamicCreater() {}

  // Static factory method for creating instances.
  //
  // Args:
  //   args: Arguments to forward to the constructor.
  //
  // Returns:
  //   Pointer to the newly created instance.
  static T* CreateObject(Targs&&... args) { return new T(std::forward<Targs>(args)...); }

  // Static registration instance.
  static Register register_;
};

// Static member initialization.
template <typename BaseT, typename T, typename... Targs>
typename DynamicCreater<BaseT, T, Targs...>::Register DynamicCreater<BaseT, T, Targs...>::register_;

}  // namespace dag_frame
