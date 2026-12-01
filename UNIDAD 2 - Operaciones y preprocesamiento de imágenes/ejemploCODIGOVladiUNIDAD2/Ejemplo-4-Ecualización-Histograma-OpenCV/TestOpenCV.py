
import cv2
import numpy as np

class TestOpenCV:

     def __init__(self):
          print('Init ...')

     def run(self):
          video = cv2.VideoCapture(0)
          frame = None
          gris = None
          ret = None

          if video.isOpened():
               cv2.namedWindow("Video", cv2.WINDOW_AUTOSIZE)
               cv2.namedWindow("Gris", cv2.WINDOW_AUTOSIZE)

               while 3==3:
                    ret, frame = video.read()
                    gris = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)

                    cv2.imshow("Video", frame)
                    cv2.imshow("Gris", gris)

                    if cv2.waitKey(23)==27:
                         break

               
               video.release()
               cv2.destroyAllWindows()


if __name__=="__main__":
     testO =TestOpenCV()
     testO.run()