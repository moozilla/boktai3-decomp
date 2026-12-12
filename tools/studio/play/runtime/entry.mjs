// This module runs in the game's worker. The guest has its own memory and
// receives only JSON. No host object or function is exposed to guest code.
import { newQuickJSWASMModuleFromVariant, DefaultIntrinsics } from './core/index.mjs';
import variant from './browser/index.mjs';

const intrinsics = { ...DefaultIntrinsics, Date: false, Promise: false, Proxy: false };
export async function loadRuntime() {
  const engine = await newQuickJSWASMModuleFromVariant(variant);
  return function run(source, milliseconds = 20) {
    if (typeof source !== 'string' || source.length > 131072)
      throw new Error('The program and frame data are too large');
    // Each frame starts from the state on the timeline. Hidden globals
    // cannot carry a later choice back into an earlier saved frame.
    const vm = engine.newContext({ intrinsics });
    const until = performance.now() + milliseconds;
    let exhausted = false, handle;
    try {
      vm.runtime.setMemoryLimit(4 * 1024 * 1024);
      vm.runtime.setMaxStackSize(192 * 1024);
      vm.runtime.setInterruptHandler(() => (exhausted ||= performance.now() > until));
      const value = vm.evalCode(source, 'mod.js', { type: 'global', strict: true });
      handle = value.error || value.value;
      if (exhausted) throw new Error('The mod took too long');
      if (value.error) throw new Error(vm.getString(handle).slice(0, 260) || 'The mod failed');
      if (vm.typeof(handle) !== 'string') throw new Error('The mod did not return frame data');
      const output = vm.getString(handle);
      if (output.length > 32768) throw new Error('Reduce the data saved by the mod');
      return JSON.parse(output);
    } finally {
      handle?.dispose();
      vm.dispose();
    }
  };
}
