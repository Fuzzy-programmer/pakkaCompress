import { useEffect, useState } from "react";

type HuffmanModule = {
  // memory
  HEAPU8: Uint8Array;

  // allocation
  _malloc(size: number): number;
  _free(ptr: number): void;

  // compression / decompression (NEW API)
  _compress_with_header(
    ptr: number,
    size: number,
    extPtr: number
  ): void;

  _decompress_with_header(ptr: number, size: number): void;

  // output helpers
  _getOutputPtr(): number;
  _getOutputSize(): number;
  _getOriginalExtension(): number;

  // string helpers
  stringToUTF8(str: string, ptr: number, maxBytes: number): void;
  UTF8ToString(ptr: number): string;
};

declare global {
  interface Window {
    HuffmanModule?: (opts?: any) => Promise<HuffmanModule>;
  }
}

export default function useWasmHuffman() {
  const [Module, setModule] = useState<HuffmanModule | null>(null);
  const [isLoaded, setIsLoaded] = useState(false);

  // -----------------------------
  // Load WASM
  // -----------------------------
  useEffect(() => {
    if (typeof window === "undefined") return;

    let mounted = true;

    const loadWasm = async () => {
      if (window.HuffmanModule) {
        const mod = await window.HuffmanModule({
          locateFile: (path: string) => `/wasm/${path}`,
        });
        if (!mounted) return;
        setModule(mod);
        setIsLoaded(true);
        return;
      }

      const script = document.createElement("script");
      script.src = "/wasm/huffman.js";
      script.async = true;

      script.onload = async () => {
        if (!window.HuffmanModule) {
          console.error("window.HuffmanModule not found");
          return;
        }

        const mod = await window.HuffmanModule({
          locateFile: (path: string) => `/wasm/${path}`,
        });

        if (!mounted) return;
        setModule(mod);
        setIsLoaded(true);
      };

      script.onerror = () => {
        console.error("Failed to load /wasm/huffman.js");
      };

      document.body.appendChild(script);
    };

    loadWasm();

    return () => {
      mounted = false;
    };
  }, []);

  // -----------------------------
  // Compress (with extension)
  // -----------------------------
  const compress = async (
    data: Uint8Array,
    extension: string
  ): Promise<Uint8Array> => {
    if (!Module) throw new Error("WASM module not loaded");

    const heap = Module.HEAPU8;

    // allocate memory
    const dataPtr = Module._malloc(data.length);
    const extPtr = Module._malloc(extension.length + 1);

    try {
      heap.set(data, dataPtr);
      Module.stringToUTF8(extension, extPtr, extension.length + 1);

      Module._compress_with_header(
        dataPtr,
        data.length,
        extPtr
      );

      const outPtr = Module._getOutputPtr();
      const outSize = Module._getOutputSize();

      return heap.slice(outPtr, outPtr + outSize);
    } finally {
      Module._free(dataPtr);
      Module._free(extPtr);
    }
  };

  // -----------------------------
  // Decompress (returns extension)
  // -----------------------------
  const decompress = async (
    data: Uint8Array
  ): Promise<{ data: Uint8Array; extension: string }> => {
    if (!Module) throw new Error("WASM module not loaded");

    const heap = Module.HEAPU8;
    const ptr = Module._malloc(data.length);

    try {
      heap.set(data, ptr);
      Module._decompress_with_header(ptr, data.length);

      const outPtr = Module._getOutputPtr();
      const outSize = Module._getOutputSize();

      const extPtr = Module._getOriginalExtension();
      const extension = extPtr ? Module.UTF8ToString(extPtr) : "";

      return {
        data: heap.slice(outPtr, outPtr + outSize),
        extension,
      };
    } finally {
      Module._free(ptr);
    }
  };

  return {
    compress,
    decompress,
    isLoaded,
  };
}
