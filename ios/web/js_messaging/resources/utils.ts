// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

import { $Object, $Array, $ } from
  '//brave/ios/web/public/js_messaging/resources/safe_builtins.js';

// Freeze an object recursively
export function recursiveFreeze(object: any, exceptions: string[] = []): any {
  const primitiveTypes = $Array.of(
    'number', 'string', 'boolean', 'null', 'undefined'
  );
  const isIgnoredClass = function(instance: any): boolean {
    return instance.constructor &&
      exceptions.includes(instance.constructor.name);
  };

  if (primitiveTypes.includes(typeof object)) {
    return object;
  }

  if (
    !object ||
    ((object as any).constructor &&
      (object as any).constructor.name === 'Object')
  ) {
    return object;
  }

  if (
    (object as any) === Object.prototype ||
    (object as any) === Function.prototype
  ) {
    return object;
  }

  if (object instanceof Object.getPrototypeOf(Uint8Array)) {
    return object;
  }

  if ($Array.isArray(object) || object instanceof Set) {
    for (const value of object as any) {
      if (!value || primitiveTypes.includes(typeof value)) {
        continue;
      }
      if (value instanceof Object.getPrototypeOf(Uint8Array)) {
        continue;
      }
      recursiveFreeze(value, exceptions);
      if (!isIgnoredClass(value)) {
        $Object.freeze($(value));
      }
    }
    return isIgnoredClass(object)
      ? $(object) : ($Object.freeze($(object)) as T);
  } else if (object instanceof Map) {
    for (const value of (object as Map<any, any>).values()) {
      if (!value || primitiveTypes.includes(typeof value)) {
        continue;
      }
      if (value instanceof Object.getPrototypeOf(Uint8Array)) {
        continue;
      }
      recursiveFreeze(value, exceptions);
      if (!isIgnoredClass(value)) {
        $Object.freeze($(value));
      }
    }
    return isIgnoredClass(object)
      ? $(object) : ($Object.freeze($(object)) as T);
  } else if (
    (object as any).constructor && (
      (object as any).constructor.name === 'Function' ||
      (object as any).constructor.name === 'AsyncFunction' ||
      (object as any).constructor.name === 'GeneratorFunction'
    )
  ) {
    return $Object.freeze($(object)) as T;
  } else {
    const prototype = $Object.getPrototypeOf(object);
    if (
      prototype &&
      prototype !== Object.prototype &&
      prototype !== Function.prototype
    ) {
      recursiveFreeze(prototype, exceptions);
      if (!isIgnoredClass(prototype)) {
        $Object.freeze($(prototype));
      }
    }

    for (const value of $Object.values(object as object)) {
      if (!value || primitiveTypes.includes(typeof value)) {
        continue;
      }
      if (value instanceof Object.getPrototypeOf(Uint8Array)) {
        continue;
      }
      recursiveFreeze(value, exceptions);
      if (!isIgnoredClass(value)) {
        $Object.freeze($(value));
      }
    }

    for (const name of $Object.getOwnPropertyNames(object as object)) {
      const descriptor =
        $Object.getOwnPropertyDescriptor(object as object, name);
      if (descriptor) {
        const values = $Array.of(
          descriptor.get, descriptor.set, descriptor.value
        );
        for (const value of values) {
          if (
            !value ||
            primitiveTypes.includes(typeof value) ||
            value instanceof Object.getPrototypeOf(Uint8Array)
          ) {
            continue;
          }
          recursiveFreeze(value, exceptions);
          if (!isIgnoredClass(value)) {
            $Object.freeze($(value));
          }
        }
        continue;
      }

      const value = (object as any)[name];
      if (!value || primitiveTypes.includes(typeof value)) {
        continue;
      }
      if (value instanceof Object.getPrototypeOf(Uint8Array)) {
        continue;
      }
      recursiveFreeze(value, exceptions);
      if (!isIgnoredClass(value)) {
        $Object.freeze($(value));
      }
    }

    return isIgnoredClass(object)
      ? $(object) : ($Object.freeze($(object)));
  }
}

export function dispatchEvent(event: Event): boolean {
  // A web page can override `window.dispatchEvent` with any value. Deleting the
  // function ensures that original and working implementation of
  // window.dispatchEvent is restored.
  const oldDispatchEvent = window.dispatchEvent;
  delete (window as any).dispatchEvent;
  const result = window.dispatchEvent(event);
  window.dispatchEvent = oldDispatchEvent;
  return result;
}

export function addEventListener(
  type: string,
  listener: EventListenerOrEventListenerObject,
  optionsOrUseCapture?: boolean | AddEventListenerOptions
): void {
  // A web page can override `window.addEventListener` with any value. Deleting
  // the function ensures that original and working implementation of
  // window.addEventListener is restored.
  const oldAddEventListener = window.addEventListener;
  delete (window as any).addEventListener;
  window.addEventListener(type, listener, optionsOrUseCapture);
  window.addEventListener = oldAddEventListener;
}
