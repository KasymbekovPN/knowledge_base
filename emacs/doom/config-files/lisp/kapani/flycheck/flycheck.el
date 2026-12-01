;;; flycheck.el --- Flycheck fucntions -*- lexical-binding: t; -*-

;;; Commentary:

;; Flycheck fucntions

;;; Code:

;; Checkdoc is always enabled in Elisp, regardless of what is specified in `flycheck-disabled-checkers`.
(defun kapani/never-disable-checkdoc-a (orig checker)
  "Treat `emacs-lisp-checkdoc' as enabled in Emacs Lisp buffers.
ORIG is the original `flycheck-disabled-checker-p'; call it with
CHECKER for every checker other than checkdoc."
  (if (and (eq checker 'emacs-lisp-checkdoc)
           (derived-mode-p 'emacs-lisp-mode))
      nil
    (funcall orig checker)))


;;; flycheck.el ends here
