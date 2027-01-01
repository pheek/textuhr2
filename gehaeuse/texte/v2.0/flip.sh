gs -o texteKopf.pdf \
	 -sDEVICE=pdfwrite \
	 -dNOPAUSE -dBATCH -dSAFER \
	 -c "<< /PageSize [562.5 337.5] /BeginPage { 562.5 0 translate -1 1 scale } >> setpagedevice" \
   -f texte.pdf

## sollte noch umdrehen, doch das geht irgendwie nicht...
pdftk texteKopf.pdf cat 1south output texteS.pdf

rm ./texteKopf.pdf
