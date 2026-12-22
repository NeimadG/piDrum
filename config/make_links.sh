#! /usr/bin/python

import os

print "pwd " + os.getcwd()

types = ["snare", "kick", "tom", "rim", "crash", "ride", "cymbal"]

os.system("rm -rf snds/links")
os.system("mkdir snds/links")

linksCreated = []

#parcourir une premiere fois pour creer la liste des fichiers
waveFiles = []
for root, dirs, files in os.walk(".", topdown=False):
   for name in files:
      # print "file : " + os.path.join(root, name)
      fullfile   = os.path.join(root, name)
      if fullfile[-3:] == "wav":
         waveFiles.append(fullfile)
         
for fullfile in waveFiles:
  fullfile_l = fullfile.lower()
  onlyfile   = os.path.basename(fullfile)
  for t in types:
    doProcess = False
    try:
        if fullfile_l.find(t.lower()) >= 0:
          doProcess = True                
    except:
      pass
      
    if doProcess:
      # print "Faire le lien : " + onlyfile + ", snds/links/" + t + "/" + onlyfile + " -> " + fullfile
      # os.system("echo Faire le lien : " + onlyfile + ", snds/links/" + t + "/" + onlyfile + " -> " + fullfile)
      # os.system("echo " + t + " snds/links/" + t + "/" + onlyfile + " " + fullfile)
      commande = "mkdir -p " + "snds/links/" + t
      os.system("echo " + commande)
      ret = os.system(commande)
      if ret != 0:
        raise Exception("Echec de la creation du repertoire")
        
      # os.system("ls -l snds/links/" + t)
      # os.system("ls -l links")
      
      
      createdLink = "\"snds/links/" + t + "/" + onlyfile + "\""
      
      lnkCnt = 1
      while createdLink in linksCreated:
        print "Lien deja cree : " + createdLink
        createdLink = "\"snds/links/" + t + "/" + onlyfile + "_" + str(lnkCnt) + "\""
        print "Nouveau lien : " + createdLink
        lnkCnt += 1

      linksCreated.append(createdLink)

      commande = "ln -s \"" + fullfile + "\"  "+ " \"snds/links/" + t + "/" + onlyfile + "\""
      os.system("echo " + commande)
      ret = os.system(commande)
      print str(ret)
      if ret != 0:
        raise Exception("Echec de la creation des liens " + str(ret))
        
              
print "pwd " + os.getcwd()
