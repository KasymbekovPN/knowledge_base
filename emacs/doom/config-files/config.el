;;; config.el --- Configurations -*- lexical-binding: t; -*-

;;; Commentary:

;; Emacs doom configurations. Changes will applied after Emacs restart(or M-x doom/reaload).
;; doom sync will needed after changes in init.el / packages.el only.

;;; Code:

(load! "lisp/org.el")
(load! "lisp/user.el" )
(load! "lisp/key.el")
(load! "lisp/ui.el")
(load! "lisp/magit.el")
(load! "lisp/wsl.el")
(load! "lisp/flycheck.el")
(load! "lisp/projectile.el")
(load! "lisp/lsp.el")
(load! "lisp/build-and-debug.el")

;;; config.el ends here

