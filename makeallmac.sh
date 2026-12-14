cd src
sh makemacosx.sh
sudo cp libagena.a /usr/local/lib
cd ..

cd ../fltk-1.4.4/editor
make clean
make
cd ../../agena
