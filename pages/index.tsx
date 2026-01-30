import { useState, useRef } from "react";
import { Toaster, toast } from "react-hot-toast";
import useWasmHuffman from "../hooks/useWasmHuffman";
import Head from "next/head";

const ALREADY_COMPRESSED_EXT = [
  "pdf", "docx", "xlsx", "pptx",
  "jpg", "jpeg", "png", "webp",
  "mp3", "mp4", "zip", "rar", "7z"
];

export default function Home() {
  const { compress, decompress, isLoaded } = useWasmHuffman();

  const [file, setFile] = useState<File | null>(null);
  const [loading, setLoading] = useState(false);
  const [outputSize, setOutputSize] = useState<number | null>(null);

  const fileInputRef = useRef<HTMLInputElement | null>(null);

  // -----------------------------
  // Helpers
  // -----------------------------
  const getExt = (name: string) =>
    name.split(".").pop()?.toLowerCase() || "";

  const removeExtension = (name: string) =>
    name.includes(".") ? name.substring(0, name.lastIndexOf(".")) : name;

  const formatSize = (bytes: number) => {
    if (bytes < 1024) return `${bytes} B`;
    if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(2)} KB`;
    return `${(bytes / (1024 * 1024)).toFixed(2)} MB`;
  };

  const compressionRatio = () => {
    if (!file || outputSize === null) return null;
    return (((file.size - outputSize) / file.size) * 100).toFixed(2);
  };

  // -----------------------------
  // File handling
  // -----------------------------
  const handleFile = (selected: File) => {
    setFile(selected);
    setOutputSize(null);

    const ext = getExt(selected.name);
    if (ALREADY_COMPRESSED_EXT.includes(ext)) {
      toast("⚠️ This file is already compressed. Size reduction may be minimal.");
    }
  };

  const handleFileChange = (e: React.ChangeEvent<HTMLInputElement>) => {
    const selected = e.target.files?.[0];
    if (selected) handleFile(selected);
  };

  const handleDrop = (e: React.DragEvent<HTMLDivElement>) => {
    e.preventDefault();
    const dropped = e.dataTransfer.files?.[0];
    if (dropped) handleFile(dropped);
  };

  // -----------------------------
  // Actions
  // -----------------------------
  const compressFile = async () => {
    if (!file || !isLoaded) return;

    setLoading(true);
    try {
      const buffer = await file.arrayBuffer();
      const data = new Uint8Array(buffer);

      // ✅ NEW: pass extension to WASM
      const ext = getExt(file.name);
      console.log("Compressing:", {
        fileName: file.name,
        size: data.length,
        ext: getExt(file.name),
      });

      const compressed = await compress(data, ext);

      console.log("Compressed size:", compressed.length);

      setOutputSize(compressed.length);

      const baseName = removeExtension(file.name);
      downloadFile(compressed, `${baseName}.huff`);

      toast.success("Compression completed");
    } catch (err) {
      console.error(err);
      toast.error("Compression failed");
    } finally {
      setLoading(false);
    }
  };


  const decompressFile = async () => {
    if (!file || !isLoaded) return;

    if (!file.name.toLowerCase().endsWith(".huff")) {
      toast.error("Only .huff files can be decompressed");
      return;
    }

    setLoading(true);
    try {
      const buffer = await file.arrayBuffer();
      const data = new Uint8Array(buffer);

      // ✅ NEW: get data + extension from WASM
      const result = await decompress(data);

      setOutputSize(result.data.length);

      const baseName = removeExtension(file.name);
      const restoredExt = result.extension || "bin";

      downloadFile(
        result.data,
        `decompressed_${baseName}.${restoredExt}`
      );

      toast.success("Decompression completed");
    } catch (err) {
      console.error(err);
      toast.error("Decompression failed");
    } finally {
      setLoading(false);
    }
  };


  // -----------------------------
  // UI
  // -----------------------------
  return (
    <>
    <Head>
      {/* Primary SEO */}
      <title>PakkaCompress – Huffman Based File Compressor</title>
      <meta
        name="description"
        content="PakkaCompress is a fast, client-side Huffman-based file compressor. Compress and decompress files locally in your browser with zero uploads."
      />
      <meta
        name="keywords"
        content="file compression, huffman coding, huffman compressor, client-side compression, wasm compression, browser file compressor"
      />
      <meta name="author" content="PakkaCompress" />

      {/* Mobile / responsiveness */}
      <meta name="viewport" content="width=device-width, initial-scale=1" />

      {/* Open Graph (social sharing) */}
      <meta property="og:title" content="PakkaCompress – Huffman Based File Compressor" />
      <meta
        property="og:description"
        content="Compress files locally in your browser using Huffman coding. No server uploads, fully private."
      />
      <meta property="og:type" content="website" />

      {/* Favicon */}
      <link rel="icon" href="/favicon.ico" />
    </Head>

    <main className="min-h-screen flex items-center justify-center bg-gray-950 text-white">

      <Toaster position="top-right" />

      <div className="w-full max-w-md p-6 rounded-xl border-2 border-dotted border-indigo-200 bg-gray-900 shadow-lg">
        <h1 className="text-2xl font-bold text-center mb-4">
          PakkaCompress 🚀
        </h1>
        
        <p className="text-center text-sm text-gray-400 mt-1 mb-4"> A client-side Huffman based comrpessor</p>
        
        
        {/* Upload Box */}
        <div
          onClick={() => fileInputRef.current?.click()}
          onDragOver={(e) => e.preventDefault()}
          onDrop={handleDrop}
          className="cursor-pointer mb-4 rounded-lg border-2 border-dashed border-gray-600 p-6 text-center hover:border-blue-500 transition"
        >
          <input
            ref={fileInputRef}
            type="file"
            hidden
            onChange={handleFileChange}
          />

          {!file ? (
            <>
              <p className="text-lg font-semibold">📂 Click or drag a file</p>
              <p className="text-sm text-gray-400 mt-1">
                Any file type supported
              </p>
            </>
          ) : (
            <>
              <p className="text-sm text-gray-300">Selected file:</p>
              <p className="font-mono break-all">{file.name}</p>
              <p className="text-xs text-gray-400 mt-1">
                {formatSize(file.size)}
              </p>
            </>
          )}
        </div>

        {/* File info */}
        {file && (
          <div className="text-sm text-gray-300 mb-4">
            <p><b>Original size:</b> {formatSize(file.size)}</p>
            {outputSize !== null && (
              <>
                <p><b>Output size:</b> {formatSize(outputSize)}</p>
                <p>
                  <b>Compression ratio:</b> {compressionRatio()}%
                </p>
              </>
            )}
          </div>
        )}

        {/* Actions */}
        <div className="flex gap-4">
          <button
            onClick={compressFile}
            disabled={!file || loading || !isLoaded}
            className="flex-1 bg-blue-600 hover:bg-blue-700 disabled:opacity-50 py-2 rounded"
          >
            Compress
          </button>

          <button
            onClick={decompressFile}
            disabled={
              !file ||
              loading ||
              !isLoaded 
            }
            className="flex-1 bg-green-600 hover:bg-green-700 disabled:opacity-50 py-2 rounded"
          >
            Decompress
          </button>
        </div>

        {loading && (
          <p className="text-center text-sm mt-4 text-gray-400">
            Processing...
          </p>
        )}

        <p className="text-xs text-gray-500 mt-6 text-center">
          PakkaCompress uses Huffman coding and WebAssembly to perform fast,
          lossless file compression directly in your browser.
        </p>

      </div>
    </main>
    
    </>
  );
}

// -----------------------------
// Download helper
// -----------------------------
function downloadFile(data: Uint8Array, filename: string) {
  const blob = new Blob([data as BlobPart], {
    type: "application/octet-stream",
  });

  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");

  a.href = url;
  a.download = filename;
  document.body.appendChild(a);
  a.click();

  document.body.removeChild(a);
  URL.revokeObjectURL(url);
}
