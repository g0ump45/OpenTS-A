package com.opents.game;

import java.io.*;
import java.net.*;

final class FreewareDownloader {
    static void download(FreewarePackage pack, File target, FreewareExtractor.Progress progress) throws IOException {
        retry(pack.label, progress, () -> transfer(pack, target, progress, new URL(pack.url)));
    }

    interface Attempt { void run() throws IOException; }

    static final class Unavailable extends IOException {
        Unavailable(String message) { super(message); }
        Unavailable(String label, IOException cause) { super(label + " unavailable. " + cause.getMessage(), cause); }
    }

    static void retry(String label, FreewareExtractor.Progress progress, Attempt request) throws IOException {
        for (int attempt = 1; ; attempt++) {
            try {
                request.run();
                return;
            } catch (IOException e) {
                if (!(e instanceof SocketTimeoutException || e instanceof SocketException
                        || e instanceof UnknownHostException || e instanceof EOFException
                        || e instanceof Unavailable) || Thread.currentThread().isInterrupted()) throw e;
                if (attempt == 3) throw new Unavailable(label, e);
                for (int tick = 0; tick < attempt * 5; tick++) {
                    progress.update("Retrying " + label + " (" + (attempt + 1) + "/3)...");
                    try { Thread.sleep(200); }
                    catch (InterruptedException stop) {
                        Thread.currentThread().interrupt();
                        throw new InterruptedIOException("Download cancelled.");
                    }
                }
            }
        }
    }

    private static void transfer(FreewarePackage pack, File target, FreewareExtractor.Progress progress,
                                 URL url) throws IOException {
        if (target.length() > pack.bytes && !target.delete()) throw new IOException("Cannot reset download.");
        long offset = target.length();
        if (offset == pack.bytes) return;
        HttpURLConnection connection = null;
        try {
            for (int hop = 0; hop <= 8; hop++) {
                if (!"https".equals(url.getProtocol())) throw new IOException("Download requires HTTPS.");
                progress.update("Connecting: " + pack.label + "...");
                connection = (HttpURLConnection)url.openConnection();
                connection.setInstanceFollowRedirects(false);
                connection.setConnectTimeout(30000); connection.setReadTimeout(30000);
                connection.setRequestProperty("User-Agent", "OpenTS-A/1.3 (Android game-file setup)");
                connection.setRequestProperty("Accept-Encoding", "identity");
                if (offset > 0) connection.setRequestProperty("Range", "bytes=" + offset + "-");
                int code = connection.getResponseCode();
                if (code == 301 || code == 302 || code == 303 || code == 307 || code == 308) {
                    String location = connection.getHeaderField("Location");
                    connection.disconnect(); connection = null;
                    if (location == null || hop == 8) throw new IOException("Invalid download redirect.");
                    url = new URL(url, location); continue;
                }
                if (code == 408 || code == 429 || code >= 500)
                    throw new Unavailable("Server returned HTTP " + code + ".");
                if (code == 200) offset = 0;
                else if (code != 206 || offset == 0
                    || !(
                        "bytes " + offset + "-" + (pack.bytes - 1) + "/" + pack.bytes).equals(connection.getHeaderField("Content-Range")))
                    throw new IOException("Download server returned HTTP " + code + ". Retry later.");
                long length = connection.getContentLengthLong();
                if (length >= 0 && length != pack.bytes - offset) throw new IOException("Source package size changed: " + pack.label);
                try (InputStream input = connection.getInputStream();
                     FileOutputStream output = new FileOutputStream(target, offset > 0)) {
                    byte[] bytes = new byte[65536]; int count;
                    while ((count = input.read(bytes)) != -1) {
                        progress.update("Downloading " + pack.label + ": " + (offset * 100 / pack.bytes)
                            + "%\n" + (offset / 1000000) + " / " + (pack.bytes / 1000000) + " MB");
                        if (offset + count > pack.bytes) throw new IOException("Source package is larger than expected.");
                        output.write(bytes, 0, count); offset += count;
                    }
                    output.getFD().sync();
                }
                if (offset != pack.bytes) throw new EOFException("Download interrupted. Retry to resume.");
                return;
            }
            throw new IOException("Too many download redirects.");
        } finally { if (connection != null) connection.disconnect(); }
    }
}
