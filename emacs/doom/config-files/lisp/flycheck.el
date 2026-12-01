;;; flycheck.el --- Flycheck configurations -*- lexical-binding: t; -*-

;;; Commentary:

;; Flycheck configuration package

;;; Code:

(load! "kapani/flycheck/flycheck.el")

(after! flycheck
  (advice-add 'flycheck-disabled-checker-p :around #'kapani/never-disable-checkdoc-a))

;;; flycheck.el ends here
