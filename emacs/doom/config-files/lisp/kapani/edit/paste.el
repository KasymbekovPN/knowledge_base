;;; paste.el --- Paste methods -*- lexical-binding: t; -*-

;;; Commentary:

;; Paste methods

;;; Code:

(defun kapani/paste ()
  "Paste; if there is selection - replace it."
  (interactive)
  (if (evil-visual-state-p)
      (call-interactively #'evil-visual-paste)
      (yank)))

;; WSLg: clipboard via wl-clipboard
(defun kapani/wl-paste-string ()
  "Return the Windows clipboard contents as a UTF-8 string."
  (let ((coding-system-for-read 'utf-8))
    (replace-regexp-in-string
     "\r" ""
     (shell-command-to-string
      "wl-paste -n --type 'text/plain;charset=utf-8' 2>/dev/null"))))

(defun kapani/wl-paste ()
  "Insert from Windows clipboard."
  (interactive)
  (insert (kapani/wl-paste-string)))

(when (executable-find "wl-paste")
  (setq interprogram-paste-function
        (lambda ()
          (let ((text (kapani/wl-paste-string)))
            (unless (or (string-empty-p text)
                        (equal text (car kill-ring)))
              text))))
  (setq interprogram-cut-function
        (lambda (text)
          (let ((process-connection-type nil)
                (coding-system-for-write 'utf-8))
            (let ((proc (start-process "wl-copy" nil "wl-copy" "-n"
                                       "--type" "text/plain;charset=utf-8")))
              (process-send-string proc text)
              (process-send-eof proc))))))

;;; paste.el ends here
