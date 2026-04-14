// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

class SafeBuiltins {
  readonly $Object: typeof Object = this.secureCopy(Object);
  readonly $Function: typeof Function = this.secureCopy(Function);
  readonly $Reflect: typeof Reflect = this.secureCopy(Reflect);
  readonly $Array: typeof Array = this.secureCopy(Array);

  constructor() {
    // TODO: Are these needed?

    // Prevent recursive calls if a page overrides these.
    // These functions can be frozen, without freezing the Function.prototype
    // functions.
    let call = this.$Function.call;
    let apply = this.$Function.apply;
    let bind = this.$Function.bind;

    call.call = call;
    call.apply = apply;

    apply.call = call;
    apply.apply = apply;

    bind.call = call;
    bind.apply = apply;
  }

  // Freeze an object and its prototype
  deepFreeze(value: any) {
    if (!value) {
      return;
    }
    this.$Object.freeze(value);
    const prototype = (value as any).prototype;
    if (prototype) {
      this.$Object.freeze(prototype);
    }
  }

  // Secure an object's attributes
  secureObject(object: any, overrideToString = true): any {
    let $Object = this.$Object;
    if (!$Object.isExtensible(object)) {
      return object;
    }
    const [toString, toStringString] = this.generateToString(object, true);

    const overrides: Record<string, any> =
      overrideToString ? {'toString': toString} : {};

    if (typeof object === 'function') {
      const $Function = this.$Function;
      const functionOverrides: Record<string, any> = {
        'call': $Function.call,
        'apply': $Function.apply,
        'bind': $Function.bind
      };
      for (const [key, val] of $Object.entries(functionOverrides)) {
        overrides[key] = val;
      }
    }

    this.secureToString(toStringString, toString, toStringString, overrides);
    this.deepFreeze(toStringString);
    this.secureToString(toString, toString, toStringString, overrides);
    this.deepFreeze(toString);

    for (const [name, property] of $Object.entries(overrides)) {
      if (name === 'toString') {
        if (
          object[name] &&
          object[name] !== Object.prototype.toString &&
          object[name] !== Object.toString
        ) {
          if (object[name] !== toString) {
            this.secureToString(object[name]);
          }
          continue;
        }

        let descriptor = $Object.getOwnPropertyDescriptor(object, name);
        if (
          descriptor &&
          descriptor.value &&
          descriptor.value !== Object.prototype.toString &&
          descriptor.value !== Object.toString
        ) {
          if (descriptor.value !== toString) {
            this.secureToString(descriptor.value);
          }
          continue;
        }

        if (typeof object.toString !== 'undefined') {
          if (
            object.toString !== Object.prototype.toString &&
            object.toString !== Object.toString
          ) {
            if (object.toString !== toString) {
              this.secureToString(object.toString);
            }
            continue;
          }
        }
      }

      let descriptor = $Object.getOwnPropertyDescriptor(object, name);
      if (!descriptor || descriptor.configurable) {
        $Object.defineProperty(object, name, {
          enumerable: false,
          configurable: name === 'toString',
          writable: name === 'toString',
          value: property
        });
      }

      descriptor = $Object.getOwnPropertyDescriptor(object, name);
      if (!descriptor || descriptor.writable) {
        object[name] = property;
        this.deepFreeze(object[name]);
      }
    }
    return object;
  }

  private generateToString(
    target: any,
    usingObjectDescriptor: boolean
  ): [() => string, () => string] {
    const toStringString = function() {
      return 'function toString() {\n    [native code]\n}';
    };

    const toString = function() {
      const name =
        typeof target.name !== 'undefined' ? target.name : '';
      const desc = `function ${name}() {\n    [native code]\n}`;
      if (usingObjectDescriptor) {
        // FIXME: In __firefox__.js this is incorrectly `typeof value` which
        //        doesn't exist, meaning this check always failed. Will have to
        //        test to fixing this breaks anything else
        return (typeof target === 'function') ? desc : '[object Object]';
      }
      return desc;
    };

    this.$Object.defineProperty(toString, 'name', {
      enumerable: false,
      configurable: true,
      writable: false,
      value: 'toString'
    });

    this.$Object.defineProperty(toStringString, 'name', {
      enumerable: false,
      configurable: true,
      writable: false,
      value: 'toString'
    });

    return [toString, toStringString];
  }

  private secureToString(
    target: any,
    toString?: any,
    toStringString?: any,
    overrides: Record<string, any> = {}
  ) {
    var fnOverrides = {...overrides};
    if ((target === toString || target === toStringString) && fnOverrides['toString']) {
      fnOverrides['toString'] = toStringString;
    }

    let $Object = this.$Object;
    for (const [name, property] of $Object.entries(fnOverrides)) {
      let descriptor = $Object.getOwnPropertyDescriptor(target, name);
      if (!descriptor || descriptor.configurable) {
        $Object.defineProperty(target, name, {
          enumerable: false,
          configurable: false,
          writable: false,
          value: property
        });
      }

      descriptor = $Object.getOwnPropertyDescriptor(target, name);
      if (!descriptor || descriptor.writable) {
        // FIXME: In __firefox__.js this is incorrectly `fn[name]` which doesn't
        //        exist, meaning this never did anything… will have to test to
        //        fixing this breaks anything else
        target[name] = property;
      }

      if (name !== 'toString') {
        this.deepFreeze(target[name]);
      }
    }
  }

  // Copies an object's signature to an object with no prototype to prevent
  // prototype polution attacks
  private secureCopy(value: any): any {
    let prototypeProperties = Object.create(null, value.prototype ?
      Object.getOwnPropertyDescriptors(value.prototype) : {});
    delete prototypeProperties['prototype'];

    let properties = Object.assign(
      Object.create(null),
      Object.getOwnPropertyDescriptors(value),
      value.prototype ? Object.getOwnPropertyDescriptors(value.prototype) :
        {}
    );

    // Do not copy the prototype.
    delete properties['prototype'];

    const self = this;
    return new Proxy(Object.create(null, properties), {
      get(target, property, _receiver) {
        if (property == 'prototype') {
          return prototypeProperties;
        }

        if (property == 'toString') {
          let descriptor = self.$Object.getOwnPropertyDescriptor(target, property);
          if (descriptor && !descriptor.configurable && !descriptor.writable) {
            return Reflect.get(target, property);
          }

          const [toString, toStringString] = self.generateToString(target, false);

          const overrides = {
            'toString': toString,
            'call': self.$Function.call,
            'apply': self.$Function.apply,
            'bind': self.$Function.bind
          };

          self.secureToString(toStringString, toString, toStringString, overrides);
          self.deepFreeze(toStringString);

          self.secureToString(toString, toString, toStringString, overrides);
          self.deepFreeze(toString);
          return toString;
        }

        return target[property];
      }
    });
  }
}

type SafeBuiltinsType = Window&(typeof globalThis)&{readonly __gSafeBuiltins: SafeBuiltins};

// Initializes window's `__gSafeBuiltins` property.
if (!(window as SafeBuiltinsType).__gSafeBuiltins) {
  Object.defineProperty(window, '__gSafeBuiltins', {
    value: Object.freeze(new SafeBuiltins()),
    writable: false,
    configurable: false,
    enumerable: false
  });
}

export const gSafeBuiltins: SafeBuiltins = (window as SafeBuiltinsType).__gSafeBuiltins;

// Export some shortcuts to items in SafeBuiltins
export const $Object = gSafeBuiltins.$Object;
export const $Function = gSafeBuiltins.$Function;
export const $Reflect = gSafeBuiltins.$Reflect;
export const $Array = gSafeBuiltins.$Array;
export const $ = gSafeBuiltins.secureObject;
