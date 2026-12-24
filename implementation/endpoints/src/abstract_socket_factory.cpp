// Copyright (C) 2014-2026 Bayerische Motoren Werke Aktiengesellschaft (BMW AG)
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.

#include "../include/abstract_socket_factory.hpp"
#include "../include/asio_socket_factory.hpp"

#include <iostream>
// --- NI modification: BEGIN ---
#include <mutex>
// --- NI modification: END ---
namespace vsomeip_v3 {

/**
 * Q: Why is this not a static local variable in the init function itself?
 * A: Because we need the capability of injecting a fake abstract socket factory,
 *    to swap out the asio sockets.
 *
 * The mutex serializes initialization and injection. The first call to get()
 * fixes the factory used for the lifetime of the process.
 *
 * Q: Why is nothing here ever destroyed?
 * A: Because an application that is not stopped keeps its io threads running past the return of
 *    main(), and every endpoint constructor starts by asking this factory for a socket. A factory
 *    that dies with the exit handlers is dereferenced afterwards. Referencing the allocations
 *    through static pointers also keeps leak checkers from reporting them as lost - the same
 *    trade-off the logger singleton makes.
 **/
static std::shared_ptr<abstract_socket_factory>& factory_storage() {
    static auto* const storage = new std::shared_ptr<abstract_socket_factory>(); // NOSONAR
    return *storage;
}

static std::mutex& factory_mutex() {
    static auto* const mutex = new std::mutex(); // NOSONAR
    return *mutex;
}

static std::shared_ptr<abstract_socket_factory> init() {
    std::lock_guard<std::mutex> lock(factory_mutex());
    auto& its_factory = factory_storage();
    if (!its_factory) {
        its_factory = std::make_shared<asio_socket_factory>();
    }
    return its_factory;
}

void set_abstract_factory(std::shared_ptr<abstract_socket_factory> ptr) {
    std::lock_guard<std::mutex> lock(factory_mutex());
    factory_storage() = std::move(ptr);
}

abstract_socket_factory* abstract_socket_factory::get() {
    static auto* const factory = new std::shared_ptr<abstract_socket_factory>(init()); // NOSONAR
    return factory->get();
}

}
