package com.opents.game;

/** Keeps one setup operation and its result available across activity recreation. */
final class GameInstallState {
    static final class Job {
        final String language;
        final boolean download;
        private volatile boolean running = true;
        private volatile boolean cancelled;
        private volatile String message;

        private Job(String language, boolean download, String message) {
            this.language = language;
            this.download = download;
            this.message = message;
        }

        boolean isRunning() { return running; }
        boolean isCancelled() { return cancelled; }
        String message() { return message; }
        void progress(String text) { message = text; }
    }

    private Job job;
    private boolean restart;

    synchronized Job begin(String language, boolean download, String message) {
        if (isRunning()) return null;
        job = new Job(language, download, message);
        return job;
    }

    synchronized Job current() { return job; }
    synchronized boolean isRunning() { return job != null && job.running; }
    synchronized boolean needsRestart() { return restart; }
    synchronized boolean blocksGame() { return restart || isRunning(); }

    synchronized void cancelDownload() {
        if (isRunning() && job.download) job.cancelled = true;
    }

    synchronized void finish(Job completed, String message, boolean restartRequired) {
        if (job != completed || !completed.running) return;
        completed.message = message;
        restart |= restartRequired;
        completed.running = false;
    }
}
