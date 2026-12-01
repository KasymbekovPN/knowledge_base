;;; config.elbuild-and-debug.el --- Build & debug configurations -*- lexical-binding: t; -*-

;;; Commentary:

;; Build & debug configurations

;;; Code:

;;; Building
;; SPC c c — compile, then ]e / [e or M-g n / M-g p to navigate through errors
(setq compilation-scroll-output 'first-error)

;;; Debug: dape (DAP)
;; GDB 14+ supports DAP natively (Ubuntu 24.04 includes GDB 15) — no separate adapter is required.
(use-package! dape
  :defer t
  :config
  (setq dape-buffer-window-arrangement 'right))

(map! :leader
      (:prefix ("d" . "debug")
       :desc "Start / attach"     "d" #'dape
       :desc "Toggle breakpoint"  "b" #'dape-breakpoint-toggle
       :desc "Continue"           "c" #'dape-continue
       :desc "Next"               "n" #'dape-next
       :desc "Step in"            "s" #'dape-step-in
       :desc "Step out"           "o" #'dape-step-out
       :desc "Restart"            "r" #'dape-restart
       :desc "Quit"               "q" #'dape-quit))

;;; build-and-debug.el ends here
